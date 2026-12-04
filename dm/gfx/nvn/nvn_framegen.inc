typedef struct {
    id<MTL4FXFrameInterpolator> fi;
    id<MTL4Compiler> comp;
    id<MTLTexture> hist[2], depth, motion, out;
    id<MTLBuffer> uv[3], uvp[3];
    NSUInteger w, h, bad_w, bad_h;
    MTLPixelFormat pf, bad_pf;
    int last, have_prev, reset, armed, armed_wait, armed_idx, pend, pend_wait, pend_idx, pn, logged;
} fg_state;
static fg_state g_fg;

int front_screen_max_fps(void);

static int fg_mode(void) {
    static int m = -1;
    if (m >= 0) return m;
    const char *e = getenv("DM_FRAMEGEN");
    m = e ? atoi(e) : 0;
    if (m != 30 && m != 60) m = 0;
    if (m == 60 && front_screen_max_fps() < 120) {
        MLOG("[RED] frame generation: 60 FPS frame gen x2 shows 120 frames a second and needs a 120 Hz screen (this one runs at %d Hz); the game runs at 60 fps without it", front_screen_max_fps());
        m = 0;
    }
    if (m) MLOG("frame generation: %d fps frame gen x2 (DM_FRAMEGEN)", m);
    return m;
}

int mtl_framegen_mode(void) { return fg_mode(); }

static void fg_release(void) {
    for (int i = 0; i < 2; i++) { res_remove(g_fg.hist[i]); g_fg.hist[i] = nil; }
    res_remove(g_fg.depth); res_remove(g_fg.motion); res_remove(g_fg.out);
    g_fg.depth = g_fg.motion = g_fg.out = nil;
    for (int i = 0; i < 3; i++) { res_remove(g_fg.uv[i]); res_remove(g_fg.uvp[i]); g_fg.uv[i] = g_fg.uvp[i] = nil; }
    g_fg.fi = nil;
    g_fg.have_prev = g_fg.pend = g_fg.armed = 0;
}

static id<MTLTexture> fg_tex(MTLPixelFormat pf, NSUInteger w, NSUInteger h, MTLTextureUsage usage, NSString *label) {
    MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pf width:w height:h mipmapped:NO];
    td.storageMode = MTLStorageModePrivate;
    td.usage = usage | MTLTextureUsageShaderRead;
    id<MTLTexture> t = [g_dev newTextureWithDescriptor:td];
    if (!t) return nil;
    t.label = label;
    res_add(t);
    return t;
}

static void fg_clear(id<MTLTexture> t, int depth) {
    id<MTL4CommandAllocator> al = [g_dev newCommandAllocator];
    id<MTL4CommandBuffer> cb = [g_dev newCommandBuffer];
    if (!al || !cb) return;
    [cb beginCommandBufferWithAllocator:al];
    MTL4RenderPassDescriptor *rp = [MTL4RenderPassDescriptor new];
    if (depth) {
        rp.depthAttachment.texture = t;
        rp.depthAttachment.loadAction = MTLLoadActionClear;
        rp.depthAttachment.storeAction = MTLStoreActionStore;
        rp.depthAttachment.clearDepth = 0.5;
    } else {
        rp.colorAttachments[0].texture = t;
        rp.colorAttachments[0].loadAction = MTLLoadActionClear;
        rp.colorAttachments[0].storeAction = MTLStoreActionStore;
        rp.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    }
    id<MTL4RenderCommandEncoder> en = [cb renderCommandEncoderWithDescriptor:rp];
    if (!en) return;
    m4_end(en);
    cb_end(cb, nil);
    MTL4CommitOptions *o = [MTL4CommitOptions new];
    [o addFeedbackHandler:^(id<MTL4CommitFeedback> f) {
        (void)al; (void)cb;
        if (f.error) { MLOG("[RED] frame generation: clear failed: %s", f.error.description.UTF8String); gpu_lost_check(f.error, "frame generation clear"); }
    }];
    pthread_mutex_lock(&g_res_commit_mu);
    [g_q4 commit:&cb count:1 options:o];
    pthread_mutex_unlock(&g_res_commit_mu);
}

static id<MTL4FXFrameInterpolator> fg_make(MTLPixelFormat pf, NSUInteger w, NSUInteger h) {
    MTLFXFrameInterpolatorDescriptor *d = [MTLFXFrameInterpolatorDescriptor new];
    d.colorTextureFormat = pf;
    d.outputTextureFormat = pf;
    d.depthTextureFormat = MTLPixelFormatDepth32Float;
    d.motionTextureFormat = MTLPixelFormatRG16Float;
    d.inputWidth = w;
    d.inputHeight = h;
    d.outputWidth = w;
    d.outputHeight = h;
    return [d newFrameInterpolatorWithDevice:g_dev compiler:g_fg.comp];
}

static int fg_setup(NSUInteger w, NSUInteger h, MTLPixelFormat pf) {
    if (g_fg.fi && g_fg.w == w && g_fg.h == h && g_fg.pf == pf) return 1;
    if (g_fg.bad_w == w && g_fg.bad_h == h && g_fg.bad_pf == pf) return 0;
    if (g_fg.fi) { present_drain_inflight(); fg_release(); }
    NSError *err = nil;
    if (!g_fg.comp) g_fg.comp = [g_dev newCompilerWithDescriptor:[MTL4CompilerDescriptor new] error:&err];
    if (!g_fg.comp || ![MTLFXFrameInterpolatorDescriptor supportsMetal4FX:g_dev]) {
        MLOG("[RED] frame generation: this GPU or OS has no Metal 4 frame interpolation; presenting without it");
        g_fg.bad_w = w; g_fg.bad_h = h; g_fg.bad_pf = pf;
        return 0;
    }
    uint64_t t0 = now_ns();
    MTLPixelFormat use = pf;
    id<MTL4FXFrameInterpolator> fi = fg_make(use, w, h);
    if (!fi && pf != MTLPixelFormatRGBA16Float) { use = MTLPixelFormatRGBA16Float; fi = fg_make(use, w, h); }
    if (!fi) {
        MLOG("[RED] frame generation: MetalFX makes no frame interpolator for %lux%lu (colour formats %lu and RGBA16Float); presenting without it", (unsigned long)w, (unsigned long)h, (unsigned long)pf);
        g_fg.bad_w = w; g_fg.bad_h = h; g_fg.bad_pf = pf;
        return 0;
    }
    id<MTLTexture> h0 = fg_tex(use, w, h, fi.colorTextureUsage | MTLTextureUsageRenderTarget, @"frame generation colour 0");
    id<MTLTexture> h1 = fg_tex(use, w, h, fi.colorTextureUsage | MTLTextureUsageRenderTarget, @"frame generation colour 1");
    id<MTLTexture> dp = fg_tex(MTLPixelFormatDepth32Float, w, h, fi.depthTextureUsage | MTLTextureUsageRenderTarget, @"frame generation depth");
    id<MTLTexture> mo = fg_tex(MTLPixelFormatRG16Float, w, h, fi.motionTextureUsage | MTLTextureUsageRenderTarget, @"frame generation motion");
    id<MTLTexture> ot = fg_tex(use, w, h, fi.outputTextureUsage, @"frame generation output");
    id<MTLBuffer> uv[3], uvp[3];
    int ok = h0 && h1 && dp && mo && ot;
    for (int i = 0; i < 3; i++) {
        uv[i] = [g_dev newBufferWithLength:sizeof(float) * PRESENT_UNIFORMS options:MTLResourceStorageModeShared];
        uvp[i] = [g_dev newBufferWithLength:sizeof(float) * PRESENT_UNIFORMS options:MTLResourceStorageModeShared];
        ok = ok && uv[i] && uvp[i];
    }
    if (!ok) {
        MLOG("[RED] frame generation: cannot make the textures for %lux%lu; presenting without it", (unsigned long)w, (unsigned long)h);
        res_remove(h0); res_remove(h1); res_remove(dp); res_remove(mo); res_remove(ot);
        g_fg.bad_w = w; g_fg.bad_h = h; g_fg.bad_pf = pf;
        return 0;
    }
    for (int i = 0; i < 3; i++) { res_add(uv[i]); res_add(uvp[i]); g_fg.uv[i] = uv[i]; g_fg.uvp[i] = uvp[i]; }
    res_commit();
    g_fg.hist[0] = h0; g_fg.hist[1] = h1; g_fg.depth = dp; g_fg.motion = mo; g_fg.out = ot;
    g_fg.fi = fi; g_fg.w = w; g_fg.h = h; g_fg.pf = pf;
    g_fg.last = 0; g_fg.have_prev = 0; g_fg.reset = 1; g_fg.pend = g_fg.armed = 0;
    fg_clear(dp, 1);
    fg_clear(mo, 0);
    MLOG("frame generation: MetalFX frame interpolator %lux%lu, colour format %lu (made in %.1f ms)", (unsigned long)w, (unsigned long)h, (unsigned long)use, (now_ns() - t0) / 1e6);
    return 1;
}

static id<MTLTexture> fg_encode(id<MTL4CommandBuffer> cb, id<MTLTexture> show, const int crop[4], double period, int alloc_i, id<MTLTexture> dst) {
    g_fg.pend = 0;
    g_fg.armed = 0;
    const double tick = 1.0 / (double)mtl_link_rate();
    const int ticks = (int)floor((period + 1e-9) / tick + 1e-9);
    NSUInteger r[4];
    if (!present_crop_rect(show, crop, r)) return nil;
    if (ticks < 2) {
        g_fg.have_prev = 0;
        if (!g_fg.logged++) MLOG("frame generation: a frame is %.1f ms and the display link ticks every %.1f ms, so there is no tick to put a generated frame in; presenting without it", period * 1e3, tick * 1e3);
        return nil;
    }
    if (!fg_setup(r[2], r[3], dst.pixelFormat)) return nil;
    const int n = g_fg.last ^ (g_fg.have_prev ? 1 : 0);
    int kind = present_encode_m4(cb, show, g_fg.hist[n], crop, g_fg.uv[alloc_i], NULL);
    if (!kind) return nil;
    id<MTLTexture> img = g_fg.hist[n];
    if (g_fg.have_prev) {
        id<MTL4FXFrameInterpolator> fi = g_fg.fi;
        mfx_order(cb, nil, MTLOriginMake(0, 0, 0), MTLSizeMake(0, 0, 0), nil);
        fi.colorTexture = g_fg.hist[n];
        fi.prevColorTexture = g_fg.hist[g_fg.last];
        fi.depthTexture = g_fg.depth;
        fi.motionTexture = g_fg.motion;
        fi.outputTexture = g_fg.out;
        fi.contentWidth = (NSInteger)g_fg.w;
        fi.contentHeight = (NSInteger)g_fg.h;
        fi.deltaTime = (float)period;
        fi.motionVectorScaleX = 1.0f;
        fi.motionVectorScaleY = 1.0f;
        fi.nearPlane = 0.1f;
        fi.farPlane = 100.0f;
        fi.fieldOfView = 60.0f;
        fi.aspectRatio = (float)g_fg.w / (float)g_fg.h;
        fi.jitterOffsetX = 0.0f;
        fi.jitterOffsetY = 0.0f;
        fi.worldToViewMatrix = matrix_identity_float4x4;
        fi.viewToClipMatrix = matrix_identity_float4x4;
        fi.depthReversed = NO;
        fi.shouldResetHistory = g_fg.reset != 0;
        g_fg.reset = 0;
        [fi encodeToCommandBuffer:cb];
        mfx_order(cb, nil, MTLOriginMake(0, 0, 0), MTLSizeMake(0, 0, 0), nil);
        img = g_fg.out;
        g_fg.armed = 1;
        g_fg.armed_wait = ticks / 2;
        g_fg.armed_idx = n;
    }
    g_fg.last = n;
    g_fg.have_prev = 1;
    return img;
}

static void fg_arm(void) {
    g_fg.pend = g_fg.armed;
    g_fg.pend_wait = g_fg.armed_wait;
    g_fg.pend_idx = g_fg.armed_idx;
    g_fg.armed = 0;
}

static int fg_pending_due(void) {
    if (!g_fg.pend) return 0;
    return --g_fg.pend_wait <= 0;
}

static void fg_present_pending(id<CAMetalDrawable> dr, double target_ts) {
    const int idx = g_fg.pend_idx;
    g_fg.pend = 0;
    id<MTLTexture> img = g_fg.hist[idx];
    if (!dr || !img || atomic_load(&g_gpu_lost) || atomic_load(&g_present_suspended)) return;
    present_pipeline(dr.texture.pixelFormat, present_route(img.pixelFormat, dr.texture.pixelFormat));
    id<MTL4CommandAllocator> al = [g_dev newCommandAllocator];
    id<MTL4CommandBuffer> cb = [g_dev newCommandBuffer];
    if (!al || !cb) { MLOG("[RED] frame generation: no command buffer for the real frame"); return; }
    id<MTLBuffer> uvb = g_fg.uvp[g_fg.pn++ % 3];
    [g_q4 waitForDrawable:dr];
    [cb beginCommandBufferWithAllocator:al];
    const int none[4] = {0, 0, 0, 0};
    int kind = present_encode_m4(cb, img, dr.texture, none, uvb, &g_fx_present);
    id<MTLResidencySet> drs = ((CAMetalLayer *)dr.layer).residencySet;
    cb_end(cb, drs);
    if (!kind) { [g_q4 signalDrawable:dr]; return; }
    MTL4CommitOptions *o = [MTL4CommitOptions new];
    [o addFeedbackHandler:^(id<MTL4CommitFeedback> f) {
        (void)al; (void)cb;
        present_completed(0, 0, f, -1, 0);
    }];
    pthread_mutex_lock(&g_pq_mu); g_pq_inflight++; pthread_mutex_unlock(&g_pq_mu);
    id<MTL4CommandBuffer> buffers[] = {cb};
    [g_q4 commit:buffers count:1 options:o];
    [g_q4 signalDrawable:dr];
    g_pq_used_q4 = 1;
    (void)target_ts;
    [dr present];
}
