// SPDX-License-Identifier: GPL-2.0-only
// Minimal OpenXR Surface/quad port based on gilankpam/kepyur native/quest/xr_screen.cpp
// and quest_jni.cpp (GPL-2.0; source credits kestrel-gnd). Adapted for fpvDROID Quest 1.
// No Horizon OS window, hand tracking, passthrough, or runtime extensions newer than required.
#include <jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#ifdef QUEST_STANDALONE
#define KP_LOGI(...) __android_log_print(ANDROID_LOG_INFO,"fpvdroid",__VA_ARGS__)
#else
#include "log.h"
#endif

namespace {
constexpr int W=960, H=720;
JavaVM* vm=nullptr;
std::thread worker;
std::atomic<bool> stop{false};
void log(const char* msg) { KP_LOGI("Quest1 XR: %s",msg); }
std::atomic<bool> menuVisible{false}, hudVisible{false};
std::atomic<float> videoScale{1.f};
struct Scene {
    JNIEnv* env;
    jobject activity;
    jmethodID surface_cb=nullptr, command_cb=nullptr, ended_cb=nullptr;
    std::string failure;
    XrInstance instance=XR_NULL_HANDLE;
    XrSystemId system=XR_NULL_SYSTEM_ID;
    XrSession session=XR_NULL_HANDLE;
    XrSpace view=XR_NULL_HANDLE;
    XrAction pointer=XR_NULL_HANDLE, findSignal=XR_NULL_HANDLE, metrics=XR_NULL_HANDLE;
    jmethodID pointer_cb=nullptr, menu_cb=nullptr;
    XrSwapchain hudChain=XR_NULL_HANDLE, menuChain=XR_NULL_HANDLE;
    XrSwapchain chain=XR_NULL_HANDLE;
    XrActionSet actions=XR_NULL_HANDLE;
    XrAction next=XR_NULL_HANDLE, prev=XR_NULL_HANDLE, scan=XR_NULL_HANDLE;
    PFN_xrPerfSettingsSetPerformanceLevelEXT perf=nullptr;
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLConfig config=nullptr;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface pbuffer=EGL_NO_SURFACE;
    jobject surface=nullptr;
    bool running=false, exiting=false, focused=false, connected=false, controls=false, firstFrame=false;
    bool ok(XrResult r,const char* where) {
        if (XR_SUCCEEDED(r)) return true;
        failure=std::string(where)+": OpenXR "+std::to_string(int(r)); log(failure.c_str()); return false;
    }
    bool fail(const char* msg) { failure=msg; log(msg); return false; }
    void checkJava() { if (env->ExceptionCheck()) { env->ExceptionDescribe(); env->ExceptionClear(); } }
    XrHandTrackerEXT rightHand=XR_NULL_HANDLE;
    PFN_xrDestroyHandTrackerEXT releaseHand=nullptr;
    PFN_xrLocateHandJointsEXT locate=nullptr;
    jmethodID hand_cb=nullptr;
    bool dragging=false, pointing=false, useAim=false, handActive=false;

    void setupHands() {
        PFN_xrCreateHandTrackerEXT createHand=nullptr;
        xrGetInstanceProcAddr(instance,"xrCreateHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&createHand));
        xrGetInstanceProcAddr(instance,"xrDestroyHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&releaseHand));
        xrGetInstanceProcAddr(instance,"xrLocateHandJointsEXT",reinterpret_cast<PFN_xrVoidFunction*>(&locate));
        if (!createHand || !releaseHand || !locate) return;
        auto type=env->GetObjectClass(activity);
        hand_cb=env->GetMethodID(type,"onHandPointer","(FFI)V");
        env->DeleteLocalRef(type);
        if (!hand_cb) { checkJava(); return; }
        XrHandTrackerCreateInfoEXT h{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
        h.hand=XR_HAND_RIGHT_EXT;
        h.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;
        auto result=createHand(session,&h,&rightHand);
        if (XR_FAILED(result)) {
            rightHand=XR_NULL_HANDLE;
            log(("hand tracker unavailable: "+std::to_string(result)).c_str());
        } else log("right hand tracker ready for menu only");
    }

    bool handInput(XrTime time) {
        if (!rightHand) return false;
        if (!menuVisible) { pointing=dragging=false; return false; }
        XrVector3f pos{};
        if (!handPose(time,pos,dragging)) {
            if (pointing) {
                env->CallVoidMethod(activity,hand_cb,0.f,0.f,jint(-1)); checkJava();
                pointing=dragging=false;
            }
            return false;
        }
        if (!pointing) log("right hand cursor active");
        pointing=true;
        const float x=720.f+(pos.x-0.09f)*4000.f;
        const float y=450.f-(pos.y+0.08f)*4000.f;
        env->CallVoidMethod(activity,hand_cb,x,y,jint(dragging)); checkJava();
        return true;
    }
    bool handPose(XrTime time,XrVector3f& pos,bool& pinch) {
        XrHandJointsLocateInfoEXT info{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
        info.baseSpace=view; info.time=time;
        XrHandJointLocationEXT joints[XR_HAND_JOINT_COUNT_EXT]{};
        XrHandJointLocationsEXT out{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
        out.jointCount=XR_HAND_JOINT_COUNT_EXT; out.jointLocations=joints;
        XrHandTrackingAimStateFB aim{XR_TYPE_HAND_TRACKING_AIM_STATE_FB};
        if (useAim) out.next=&aim;
        const bool active=XR_SUCCEEDED(locate(rightHand,&info,&out)) && out.isActive;
        if (active!=handActive) {
            handActive=active;
            log(active?"right hand active":"right hand lost");
        }
        if (!active) { pinch=false; return false; }
        for (auto joint:{XR_HAND_JOINT_INDEX_TIP_EXT,XR_HAND_JOINT_THUMB_TIP_EXT,XR_HAND_JOINT_INDEX_PROXIMAL_EXT})
            if (!(joints[joint].locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) return false;
        pos=joints[XR_HAND_JOINT_INDEX_PROXIMAL_EXT].pose.position;
        const auto a=joints[XR_HAND_JOINT_INDEX_TIP_EXT].pose.position;
        const auto b=joints[XR_HAND_JOINT_THUMB_TIP_EXT].pose.position;
        float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
        float threshold=pinch?0.045f:0.030f;
        pinch=(aim.status & XR_HAND_TRACKING_AIM_INDEX_PINCHING_BIT_FB) ||
              x*x+y*y+z*z<threshold*threshold;
        return true;
    }
    ~Scene() {
        if (rightHand) releaseHand(rightHand);
        // Stop fpvDROID from drawing to the Android Surface before destroying it.
        if (connected) { env->CallVoidMethod(activity,surface_cb,static_cast<jobject>(nullptr)); checkJava(); }
        if (surface) env->DeleteGlobalRef(surface);
        hudVisible=false;
        if (hudChain) xrDestroySwapchain(hudChain);
        menuVisible=false;
        if (menuChain) xrDestroySwapchain(menuChain);
        if (chain) xrDestroySwapchain(chain);
        if (view) xrDestroySpace(view);
        if (session) xrDestroySession(session);
        if (actions) xrDestroyActionSet(actions);
        if (instance) xrDestroyInstance(instance);
        if (display!=EGL_NO_DISPLAY) {
            eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
            if (pbuffer!=EGL_NO_SURFACE) eglDestroySurface(display,pbuffer);
            if (context!=EGL_NO_CONTEXT) eglDestroyContext(display,context);
            eglTerminate(display);
        }
    }
    bool init() {
        log("r8: init beginning (Quest-only manifest)");
        jclass cls=env->GetObjectClass(activity);
        surface_cb=env->GetMethodID(cls,"onXrSurface","(Landroid/view/Surface;)V");
        command_cb=env->GetMethodID(cls,"onXrCommand","(I)V");
        ended_cb=env->GetMethodID(cls,"onXrEnded","(Ljava/lang/String;)V");
        menu_cb=env->GetMethodID(cls,"onMenuSurface","(Landroid/view/Surface;)V");
        pointer_cb=env->GetMethodID(cls,"onPointer","(FFZ)V");
        env->DeleteLocalRef(cls);
        if (!menu_cb || !pointer_cb || !surface_cb || !command_cb || !ended_cb || env->ExceptionCheck()) { checkJava(); return fail("JNI callbacks missing"); }
        log("query xrInitializeLoaderKHR");
        PFN_xrInitializeLoaderKHR loader=nullptr;
        if (!ok(xrGetInstanceProcAddr(XR_NULL_HANDLE,"xrInitializeLoaderKHR",reinterpret_cast<PFN_xrVoidFunction*>(&loader)),"loader function") || !loader) return false;
        XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
        li.applicationVM=vm; li.applicationContext=activity;
        log("calling xrInitializeLoaderKHR");
        if (!ok(loader(reinterpret_cast<const XrLoaderInitInfoBaseHeaderKHR*>(&li)),"loader init")) return false;
        log("loader initialized; enumerate extensions");
        uint32_t count=0;
        if (!ok(xrEnumerateInstanceExtensionProperties(nullptr,0,&count,nullptr),"extension count")) return false;
        std::vector<XrExtensionProperties> have(count,XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES});
        if (!ok(xrEnumerateInstanceExtensionProperties(nullptr,count,&count,have.data()),"extensions")) return false;
        auto has=[&](const char* n){ return std::any_of(have.begin(),have.end(),[&](const auto& e){return !strcmp(e.extensionName,n);}); };
        std::vector<const char*> exts={XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME,
            XR_KHR_ANDROID_SURFACE_SWAPCHAIN_EXTENSION_NAME,XR_FB_COMPOSITION_LAYER_IMAGE_LAYOUT_EXTENSION_NAME};
        for (auto e:exts) if (!has(e)) { failure=std::string("Missing runtime extension: ")+e; log(failure.c_str()); return false; }
        const bool handSupport=has(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
        if (handSupport) exts.push_back(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
        else log("runtime lacks XR_EXT_hand_tracking");
        useAim=handSupport && has(XR_FB_HAND_TRACKING_AIM_EXTENSION_NAME);
        if (useAim) exts.push_back(XR_FB_HAND_TRACKING_AIM_EXTENSION_NAME);
        log(useAim?"hand input: Meta aim and joints":"hand input: joints only");
        const bool performance=has(XR_EXT_PERFORMANCE_SETTINGS_EXTENSION_NAME);
        if (performance) exts.push_back(XR_EXT_PERFORMANCE_SETTINGS_EXTENSION_NAME);
        XrInstanceCreateInfoAndroidKHR ai{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR}; ai.applicationVM=vm; ai.applicationActivity=activity;
        XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO}; ci.next=&ai;
        strcpy(ci.applicationInfo.applicationName,"fpvDROID Quest 1");
        strcpy(ci.applicationInfo.engineName,"fpvDROID"); ci.applicationInfo.apiVersion=XR_API_VERSION_1_0;
        ci.enabledExtensionCount=uint32_t(exts.size()); ci.enabledExtensionNames=exts.data();
        log("calling xrCreateInstance (OpenXR 1.0)");
        if (!ok(xrCreateInstance(&ci,&instance),"create instance")) return false;
        log("instance created");
        if (performance) xrGetInstanceProcAddr(instance,"xrPerfSettingsSetPerformanceLevelEXT",reinterpret_cast<PFN_xrVoidFunction*>(&perf));
        XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO}; si.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        if (!ok(xrGetSystem(instance,&si,&system),"get system")) return false;
        log("system found; creating EGL context");
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (!eglInitialize(display,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return fail("EGL initialization failed");
        const EGLint attr[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
        EGLint n=0;
        if (!eglChooseConfig(display,attr,&config,1,&n) || n<1) return fail("EGL configuration unavailable");
        const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
        const EGLint pa[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,ca); pbuffer=eglCreatePbufferSurface(display,config,pa);
        if (context==EGL_NO_CONTEXT || pbuffer==EGL_NO_SURFACE || !eglMakeCurrent(display,pbuffer,pbuffer,context)) return fail("EGL context failed");
        PFN_xrGetOpenGLESGraphicsRequirementsKHR requirements=nullptr;
        xrGetInstanceProcAddr(instance,"xrGetOpenGLESGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements));
        XrGraphicsRequirementsOpenGLESKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
        if (!requirements || !ok(requirements(instance,system,&req),"graphics requirements")) return false;
        XrGraphicsBindingOpenGLESAndroidKHR gb{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR}; gb.display=display; gb.config=config; gb.context=context;
        XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO}; sc.next=&gb; sc.systemId=system;
        log("calling xrCreateSession");
        if (!ok(xrCreateSession(instance,&sc,&session),"create session")) return false;
        log("session created");
        XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO}; rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW; rs.poseInReferenceSpace.orientation.w=1;
        if (!ok(xrCreateReferenceSpace(session,&rs,&view),"create head space")) return false;
        if (handSupport) setupHands();
        PFN_xrCreateSwapchainAndroidSurfaceKHR create=nullptr;
        xrGetInstanceProcAddr(instance,"xrCreateSwapchainAndroidSurfaceKHR",reinterpret_cast<PFN_xrVoidFunction*>(&create));
        XrSwapchainCreateInfo sw{XR_TYPE_SWAPCHAIN_CREATE_INFO}; sw.width=W; sw.height=H;
        // Kepyur's Meta-runtime-tested surface swapchain fields: all unused counts/format/usage are zero.
        log("calling xrCreateSwapchainAndroidSurfaceKHR");
        jobject returned=nullptr;
        if (!create || !ok(create(session,&sw,&chain,&returned),"Android Surface swapchain") || !returned) return false;
        surface=env->NewGlobalRef(returned); // Don't delete the runtime's reference (Kepyur found it is global on Meta).
        if (!surface) return fail("Global Surface reference failed");
        sw.width=1440; sw.height=900;
        jobject panel=nullptr;
        if (!ok(create(session,&sw,&menuChain,&panel),"menu surface") || !panel) return false;
        env->CallVoidMethod(activity,menu_cb,panel);
        sw.width=960; sw.height=60;
        jobject hud=nullptr;
        if (XR_SUCCEEDED(create(session,&sw,&hudChain,&hud)) && hud) {
            auto type=env->GetObjectClass(activity);
            auto callback=env->GetMethodID(type,"onHudSurface","(Landroid/view/Surface;)V");
            env->DeleteLocalRef(type);
            if (callback) env->CallVoidMethod(activity,callback,hud);
            checkJava();
        } else log("HUD surface unavailable");
        log("menu surface created; setup touch bindings");
        setupControls();
        log("connecting fpvDROID renderer");
        env->CallVoidMethod(activity,surface_cb,surface); connected=true;
        if (env->ExceptionCheck()) { checkJava(); return fail("fpvDROID Surface connection failed"); }
        log("Native 960x720 head-locked Surface connected"); return true;
    }
    void setupControls() {
        XrActionSetCreateInfo a{XR_TYPE_ACTION_SET_CREATE_INFO}; strcpy(a.actionSetName,"fpv"); strcpy(a.localizedActionSetName,"FPV");
        if (!ok(xrCreateActionSet(instance,&a,&actions),"action set")) return;
        auto make=[&](const char* name,const char* label,XrAction& out){
            XrActionCreateInfo i{XR_TYPE_ACTION_CREATE_INFO}; i.actionType=XR_ACTION_TYPE_BOOLEAN_INPUT;
            strcpy(i.actionName,name); strcpy(i.localizedActionName,label);
            return ok(xrCreateAction(actions,&i,&out),"create action");
        };
        if (!make("next","Next channel",next)||!make("prev","Previous channel",prev)||!make("menu","Settings",scan)||!make("scan","Scan",findSignal)||!make("metrics","Performance",metrics)) return;
        XrActionCreateInfo stick{XR_TYPE_ACTION_CREATE_INFO};
        stick.actionType=XR_ACTION_TYPE_VECTOR2F_INPUT;
        strcpy(stick.actionName,"pointer"); strcpy(stick.localizedActionName,"Menu cursor");
        if (!ok(xrCreateAction(actions,&stick,&pointer),"pointer")) return;
        XrPath profile=XR_NULL_PATH; XrActionSuggestedBinding b[6]={{next,XR_NULL_PATH},{prev,XR_NULL_PATH},{scan,XR_NULL_PATH},{pointer,XR_NULL_PATH},{findSignal,XR_NULL_PATH},{metrics,XR_NULL_PATH}};
        if (!ok(xrStringToPath(instance,"/interaction_profiles/oculus/touch_controller",&profile),"touch profile")) return;
        const char* paths[]={"/user/hand/right/input/a/click","/user/hand/right/input/b/click","/user/hand/left/input/menu/click","/user/hand/right/input/thumbstick","/user/hand/left/input/x/click","/user/hand/left/input/y/click"};
        for (int i=0;i<6;i++) if (!ok(xrStringToPath(instance,paths[i],&b[i].binding),"control path")) return;
        XrInteractionProfileSuggestedBinding sb{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING}; sb.interactionProfile=profile; sb.countSuggestedBindings=6; sb.suggestedBindings=b;
        if (!ok(xrSuggestInteractionProfileBindings(instance,&sb),"Touch bindings")) return;
        XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO}; at.countActionSets=1; at.actionSets=&actions;
        controls=ok(xrAttachSessionActionSets(session,&at),"attach controls");
    }
    void input(bool byHand) {
        if (!controls || !focused) return;
        XrActiveActionSet active{actions,XR_NULL_PATH}; XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO}; sync.countActiveActionSets=1; sync.activeActionSets=&active;
        if (XR_FAILED(xrSyncActions(session,&sync))) return;
        auto pressed=[&](XrAction action){ XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO}; g.action=action; XrActionStateBoolean b{XR_TYPE_ACTION_STATE_BOOLEAN}; return XR_SUCCEEDED(xrGetActionStateBoolean(session,&g,&b)) && b.isActive && b.changedSinceLastSync && b.currentState; };
        int cmd=99;
        if (pressed(scan)) cmd=2;
        else if (byHand) return;
        else if (menuVisible) {
            if (pressed(prev)) cmd=2;
            else {
                XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO}; g.action=pointer;
                XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};
                xrGetActionStateVector2f(session,&g,&v);
                g.action=next;
                XrActionStateBoolean a{XR_TYPE_ACTION_STATE_BOOLEAN};
                xrGetActionStateBoolean(session,&g,&a);
                env->CallVoidMethod(activity,pointer_cb,v.currentState.x,v.currentState.y,
                                    static_cast<jboolean>(a.isActive && a.currentState));
                checkJava();
            }
        } else cmd=pressed(metrics)?3:pressed(next)?1:pressed(prev)?-1:pressed(findSignal)?0:99;
        if (cmd!=99) { env->CallVoidMethod(activity,command_cb,jint(cmd)); checkJava(); }
    }
    bool events() {
        XrEventDataBuffer buffer{XR_TYPE_EVENT_DATA_BUFFER}; XrResult result;
        while ((result=xrPollEvent(instance,&buffer))==XR_SUCCESS) {
            if (buffer.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) { exiting=true; return true; }
            if (buffer.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
                auto& e=*reinterpret_cast<const XrEventDataSessionStateChanged*>(&buffer);
                log((std::string("session state ")+std::to_string(int(e.state))).c_str());
                focused=e.state==XR_SESSION_STATE_FOCUSED;
                switch (e.state) {
                case XR_SESSION_STATE_READY: {
                    XrSessionBeginInfo b{XR_TYPE_SESSION_BEGIN_INFO}; b.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    if (!ok(xrBeginSession(session,&b),"begin session")) return false;
                    running=true;
                    if (perf) {
                        auto r=perf(session,XR_PERF_SETTINGS_DOMAIN_CPU_EXT,XR_PERF_SETTINGS_LEVEL_SUSTAINED_HIGH_EXT);
                        log(XR_SUCCEEDED(r)?"CPU sustained-high requested":"CPU performance request refused");
                    }
                    break;
                }
                case XR_SESSION_STATE_STOPPING: if(running) { if(!ok(xrEndSession(session),"end session"))return false; running=false; } break;
                case XR_SESSION_STATE_EXITING: case XR_SESSION_STATE_LOSS_PENDING: exiting=true; break;
                default: break;
                }
            }
            buffer={XR_TYPE_EVENT_DATA_BUFFER};
        }
        return result==XR_EVENT_UNAVAILABLE || ok(result,"poll events");
    }
    bool frame() {
        if (!events() || exiting) return false;
        if (!running) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); return true; }
        XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO}; XrFrameState fs{XR_TYPE_FRAME_STATE};
        if(!ok(xrWaitFrame(session,&wi,&fs),"wait frame")) return false;
        XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO}; if(!ok(xrBeginFrame(session,&bi),"begin frame"))return false;
        // Keep syncing actions during hand input so controller events cannot accumulate.
        if (focused) {
            const bool byHand=handInput(fs.predictedDisplayTime);
            input(byHand);
        }
        XrCompositionLayerImageLayoutFB flip{XR_TYPE_COMPOSITION_LAYER_IMAGE_LAYOUT_FB}; flip.flags=XR_COMPOSITION_LAYER_IMAGE_LAYOUT_VERTICAL_FLIP_BIT_FB;
        XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD}; quad.next=&flip; quad.space=view; quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
        quad.subImage.swapchain=chain; quad.subImage.imageRect={{0,0},{W,H}}; quad.pose.orientation.w=1; quad.pose.position.z=-1.5f;
        const float scale=videoScale.load();
        quad.size={1.5f*scale,1.125f*scale}; // about 53 degrees horizontal, same image in both eyes
        const bool panel=menuVisible;
        if (panel) {
            quad.subImage.swapchain=menuChain;
            quad.subImage.imageRect={{0,0},{1440,900}};
            quad.size={1.36f,0.85f};
        }
        XrCompositionLayerQuad hud=quad;
        hud.next=&flip; // Same Android Canvas orientation as the menu.
        hud.subImage.swapchain=hudChain;
        hud.subImage.imageRect={{0,0},{960,60}};
        hud.size={1.5f,0.09375f};
        hud.pose.position.y=0.5625f*scale+0.0565f;
        const XrCompositionLayerBaseHeader* layers[]={
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad),
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&hud)};
        const bool stats=!panel && hudChain && hudVisible;
        XrFrameEndInfo ei{XR_TYPE_FRAME_END_INFO}; ei.displayTime=fs.predictedDisplayTime; ei.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        ei.layerCount=fs.shouldRender?(stats?2u:1u):0u; ei.layers=fs.shouldRender?layers:nullptr;
        const bool ended=ok(xrEndFrame(session,&ei),"end frame");
        if (ended && fs.shouldRender && !firstFrame) { firstFrame=true; log("first native XR frame submitted"); }
        return ended;
    }
};
void run(jobject activity) {
    JNIEnv* env=nullptr;
    if(vm->AttachCurrentThread(&env,nullptr)!=JNI_OK) return;
    std::string reason;
    {
        Scene s{env,activity};
        if(s.init()) while(!stop && s.frame()) {}
        reason=s.failure.empty()?"OpenXR session ended":s.failure;
    }
    if(!stop) {
        jclass c=env->GetObjectClass(activity); jmethodID m=env->GetMethodID(c,"onXrEnded","(Ljava/lang/String;)V");
        jstring msg=env->NewStringUTF(reason.c_str());
        if(m && msg) env->CallVoidMethod(activity,m,msg);
        if(env->ExceptionCheck()) {env->ExceptionDescribe(); env->ExceptionClear();}
        if(msg)env->DeleteLocalRef(msg); env->DeleteLocalRef(c);
    }
    env->DeleteGlobalRef(activity); vm->DetachCurrentThread();
}
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_fpvdroid_app_QuestMenuBridge_start(JNIEnv* env,jclass,jobject activity) {
    if(worker.joinable())return JNI_FALSE;
    if(env->GetJavaVM(&vm)!=JNI_OK)return JNI_FALSE;
    jobject ref=env->NewGlobalRef(activity); if(!ref)return JNI_FALSE;
    stop=false;
    try { worker=std::thread(run,ref); } catch(...) { env->DeleteGlobalRef(ref); return JNI_FALSE; }
    return JNI_TRUE;
}
extern "C" JNIEXPORT void JNICALL Java_com_fpvdroid_app_QuestMenuBridge_stop(JNIEnv*,jclass) { stop=true; if(worker.joinable())worker.join(); }

extern "C" JNIEXPORT void JNICALL Java_com_fpvdroid_app_QuestMenuBridge_showMenu(JNIEnv*,jclass,jboolean show) {
    menuVisible=show;
}

extern "C" JNIEXPORT void JNICALL Java_com_fpvdroid_app_QuestMenuBridge_showHud(JNIEnv*,jclass,jboolean show) {
    hudVisible=show;
}

extern "C" JNIEXPORT void JNICALL Java_com_fpvdroid_app_QuestMenuBridge_setScale(JNIEnv*,jclass,jfloat scale) {
    videoScale=std::clamp(scale,0.2f,1.5f);
}
