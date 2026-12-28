// libgpud_shim.so for Mali Avalon r49p1 on agate (MT6893, 6.12 / Android 17)
// Keeps real GpuAuxBlitAHardwareBuffer, exports __libcpp_verbose_abort for
// VNDK v31, and stubs the missing gpud* hooks imported by lyriq's Mali libs.

typedef unsigned int uint32_t;
typedef int int32_t;
typedef unsigned long size_t;

typedef struct AHardwareBuffer AHardwareBuffer;
typedef struct AHardwareBuffer_Desc {
    uint32_t width, height, layers, format;
    unsigned long usage;
    uint32_t stride, rfu0;
    unsigned long rfu1;
} AHardwareBuffer_Desc;

typedef struct AHardwareBuffer_Plane {
    void *data;
    uint32_t pixelStride, rowStride;
} AHardwareBuffer_Plane;

typedef struct AHardwareBuffer_Planes {
    uint32_t planeCount;
    AHardwareBuffer_Plane planes[4];
} AHardwareBuffer_Planes;

typedef struct ARect { int32_t left, top, right, bottom; } ARect;
typedef struct { char __private[40]; } my_pthread_mutex_t;

extern int pthread_mutex_lock(my_pthread_mutex_t *);
extern int pthread_mutex_unlock(my_pthread_mutex_t *);
extern void *dlopen(const char *filename, int flag);
extern void *dlsym(void *handle, const char *symbol);
extern char *dlerror(void);
extern int __android_log_print(int prio, const char *tag, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, size_t n);
extern void AHardwareBuffer_describe(const AHardwareBuffer *buf, AHardwareBuffer_Desc *outDesc);
extern int AHardwareBuffer_lockPlanes(AHardwareBuffer *buf, unsigned long usage, int32_t fence,
                                      const ARect *rect, AHardwareBuffer_Planes *outPlanes);
extern int AHardwareBuffer_unlock(AHardwareBuffer *buf, int32_t *fence);

#define RTLD_NOW 2
#define RTLD_GLOBAL 0x100
#define ANDROID_LOG_ERROR 6

static my_pthread_mutex_t g_lock;
static int g_init;
static void *g_ctx;
static void *(*g_create)(int, int);
static int (*g_prepare)(void *, AHardwareBuffer *);
static AHardwareBuffer *(*g_get_aux)(void *);

__attribute__((visibility("default")))
int GpuAuxBlitAHardwareBuffer(AHardwareBuffer *src, AHardwareBuffer *dst) {
    int ret = -1;
    pthread_mutex_lock(&g_lock);
    if (!src || !dst) goto out;
    if (!g_init) {
        g_init = 1;
        void *h = dlopen("libgpu_aux.so", RTLD_NOW | RTLD_GLOBAL);
        if (!h) {
            __android_log_print(ANDROID_LOG_ERROR, "gpud_shim", "dlopen libgpu_aux.so: %s", dlerror());
            goto out;
        }
        g_create = dlsym(h, "GpuAuxCreateContext");
        g_prepare = dlsym(h, "GpuAuxPrepareBuffer");
        g_get_aux = dlsym(h, "GpuAuxGetCurrentAuxBuffer");
        if (!g_create || !g_prepare || !g_get_aux) {
            __android_log_print(ANDROID_LOG_ERROR, "gpud_shim", "libgpu_aux symbols missing");
            goto out;
        }
        g_ctx = g_create(17, 2);
        if (!g_ctx) {
            __android_log_print(ANDROID_LOG_ERROR, "gpud_shim", "GpuAuxCreateContext failed");
            goto out;
        }
    }
    if (!g_ctx) goto out;
    if (g_prepare(g_ctx, src) != 0) goto out;
    AHardwareBuffer *aux = g_get_aux(g_ctx);
    if (!aux) goto out;

    AHardwareBuffer_Desc ad = {0}, dd = {0};
    AHardwareBuffer_describe(aux, &ad);
    AHardwareBuffer_describe(dst, &dd);

    AHardwareBuffer_Planes ap = {0}, dp = {0};
    if (AHardwareBuffer_lockPlanes(aux, 3UL, -1, (const ARect *)0, &ap) != 0)
        goto out;
    if (AHardwareBuffer_lockPlanes(dst, 0x30UL, -1, (const ARect *)0, &dp) != 0) {
        AHardwareBuffer_unlock(aux, (int32_t *)0);
        goto out;
    }

    uint32_t w = (ad.width < dd.width) ? ad.width : dd.width;
    uint32_t h = (ad.height < dd.height) ? ad.height : dd.height;
    if (ap.planeCount >= 2 && dp.planeCount >= 2) {
        for (uint32_t y = 0; y < h; y++)
            memcpy((char *)dp.planes[0].data + (size_t)y * dp.planes[0].rowStride,
                   (const char *)ap.planes[0].data + (size_t)y * ap.planes[0].rowStride, w);
        for (uint32_t y = 0; y < (h >> 1); y++)
            memcpy((char *)dp.planes[1].data + (size_t)y * dp.planes[1].rowStride,
                   (const char *)ap.planes[1].data + (size_t)y * ap.planes[1].rowStride, w);
        ret = 0;
    }
    AHardwareBuffer_unlock(aux, (int32_t *)0);
    AHardwareBuffer_unlock(dst, (int32_t *)0);
out:
    pthread_mutex_unlock(&g_lock);
    return ret;
}

__attribute__((visibility("default"))) long ged_fr_swd_frame_destroy(void) { return 0; }
__attribute__((visibility("default"))) long ged_fr_swd_mark_frame(void) { return 0; }
__attribute__((visibility("default"))) void _ZNSt3__122__libcpp_verbose_abortEPKcz(const char *fmt, ...) {
    (void)fmt;
    __builtin_trap();
}
__attribute__((visibility("default"))) long gpudClEnqueueNDRangeKernel(void) { return 0; }
__attribute__((visibility("default"))) long gpudDumpShaderCompiler(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglChooseConfig(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglCreateContext(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglCreateImageKHR(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglCreatePbufferSurface(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglCreateWindowSurface(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglDestroyContext(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglMakeCurrent(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglSetBlobCacheFuncsANDROID(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglSwapBuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglSwapBuffersWithDamageEXT(void) { return 0; }
__attribute__((visibility("default"))) long gpudEglSwapBuffersWithDamageKHR(void) { return 0; }
__attribute__((visibility("default"))) long gpudGetDjb2Hash(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlAttachShader(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBindBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBindFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBindRenderbuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBindTexture(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBlendFunc(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBlitFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBufferData(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlBufferSubData(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClear(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearBufferfi(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearBufferfv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearBufferiv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearBufferuiv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearColor(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearDepthf(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlClearStencil(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCompileShader(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCompressedTexImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCompressedTexImage3D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCompressedTexSubImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCompressedTexSubImage3D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCopyTexImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCopyTexSubImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCopyTexSubImage3D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlCreateShader(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDepthMask(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDetectDequeueBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDetectError(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDetectGetLocation(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDetectShaderSource(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDetectViewport(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDiscardFramebufferEXT(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDraw(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDrawBuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDrawCommon(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlDumpIntermediateTexImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlEGLImageTargetTexture2DOES(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlFlushMappedBufferRange(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlFramebufferRenderbuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlFramebufferTexture2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlGenBuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlGenFramebuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlGenRenderbuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlGetIntegerv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlGetString(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlInvalidateFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlInvalidateSubFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlLinkProgram(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlMapBufferRange(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlPolygonOffset(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlReadBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlReadPixels(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlRenderbufferStorage(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlSamplerParameterf(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlSamplerParameteri(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlScissor(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlShaderSource(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexImage3D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexParameterf(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexParameteri(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexStorage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexSubImage2D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlTexSubImage3D(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformMatrixfv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformf(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformfv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformi(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformiv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformui(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUniformuiv(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUnmapBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlUseProgram(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlVertexAttribIPointer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlVertexAttribPointer(void) { return 0; }
__attribute__((visibility("default"))) long gpudGlViewport(void) { return 0; }
__attribute__((visibility("default"))) long gpudIsLoggingEnabled(void) { return 0; }
__attribute__((visibility("default"))) long gpudIsVkAllocateMemoryDumpOrHackEnabled(void) { return 0; }
__attribute__((visibility("default"))) long gpudIsVkFramebufferDumpEnabled(void) { return 0; }
__attribute__((visibility("default"))) long gpudIsVkFramebufferDumpStarted(void) { return 0; }
__attribute__((visibility("default"))) long gpudIsVkMapMemoryDumpOrHackEnabled(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscBindFramebufferClear(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisableCOW(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisableCRC(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisableCompilerCache(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisableExternalFBC(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisableInternalAFBC(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscDisablePilotShader(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscEnableDumpIntermediateTexImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscEnableRobustnessV2(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscFakeBarrierAfterCopy(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscFinish(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscIgnoreRelaxedPrecision(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscSkipInvalidateFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudMiscTexInitialClear(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkAllocateCommandBuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkAllocateDescriptorSets(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkAllocateMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkBeginCommandBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkBindBufferMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkBindBufferMemory2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkBindImageMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkBindImageMemory2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBeginRenderPass(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBeginRenderPass2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBindDescriptorSets(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBindIndexBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBindPipeline(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdBindVertexBuffers(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdClearAttachments(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdClearColorImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyBuffer2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyBufferToImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyBufferToImage2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyImage2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyImageToBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdCopyImageToBuffer2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdDispatch(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdDraw(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdDrawIndexed(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdEndRenderPass(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdExecuteCommands(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdNextSubpass(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdNextSubpass2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdPipelineBarrier(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdPushConstants(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdSetScissor(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCmdSetViewport(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateCommandPool(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateComputePipelines(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateDescriptorPool(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateDescriptorSetLayout(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateDescriptorUpdateTemplate(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateDevice(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateFence(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateGraphicsPipelines(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateImageView(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateInstance(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreatePipelineLayout(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateRenderPass(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateRenderPass2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateSampler(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateSamplerYcbcrConversion(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateSemaphore(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkCreateShaderModule(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyCommandPool(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyDescriptorPool(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyDescriptorSetLayout(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyDescriptorUpdateTemplate(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyFence(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyImage(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyImageView(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyInstance(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyPipeline(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyPipelineLayout(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyRenderPass(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroySampler(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroySamplerYcbcrConversion(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroySemaphore(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDestroyShaderModule(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDetectDeviceLost(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpBindPipelineShaders(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpDescriptorSets(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpDescriptorSetsWhenUpdating(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpDescriptorSetsWithTemplateWhenUpdating(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpFramebuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkDumpRenderPassFB(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkEndCommandBuffer(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkEnumeratePhysicalDevices(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkFlushMappedMemoryRanges(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkFreeDescriptorSets(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkFreeMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetDeviceQueue(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetDeviceQueue2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceFeatures(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceFeatures2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceMemoryProperties(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceMemoryProperties2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceProperties(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceProperties2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceQueueFamilyProperties(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkGetPhysicalDeviceQueueFamilyProperties2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkHackShaderModule(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkInvalidateMappedMemoryRanges(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkMapMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkQueueSubmit(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkQueueSubmit2(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkResetFences(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkUnmapMemory(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkUpdateDescriptorSetWithTemplate(void) { return 0; }
__attribute__((visibility("default"))) long gpudVkUpdateDescriptorSets(void) { return 0; }
