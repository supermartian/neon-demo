// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT

// Geometry, the camera and the musical cues all run in the same WASM reactor.
// Separate views into its heap keep frame uploads free of intermediate JS arrays.
export async function createRenderer(canvas, progress) {
    const g = canvas.getContext("webgl2", {
        antialias: false, alpha: false, depth: false, powerPreference: "high-performance"
    });
    if (!g) throw Error("WebGL 2 不可用，请启用浏览器硬件加速");
    const hdr = g.getExtension("EXT_color_buffer_float") || g.getExtension("EXT_color_buffer_half_float");
    const format = hdr ? g.RGBA16F : g.RGBA8;
    const small = matchMedia("(pointer:coarse)").matches || navigator.deviceMemory <= 4;
    // Geometry goes into an HDR framebuffer. Canvas antialiasing would only
    // smooth the edges of the final full-screen triangle.
    const clip = g.getExtension("EXT_clip_control");
    if (clip) clip.clipControlEXT(clip.LOWER_LEFT_EXT, clip.ZERO_TO_ONE_EXT);
    const depthFormat = clip ? g.DEPTH_COMPONENT32F : g.DEPTH_COMPONENT24;
    const counts = fmt => g.getInternalformatParameter(g.RENDERBUFFER,fmt,g.SAMPLES);
    const options = (small ? [2,4] : [4,2]).filter(n =>
        counts(format).includes(n) && counts(depthFormat).includes(n));
    const maxWidth = small ? 1280 : 1920;
    const textures = fetch("textures.bin").then(r => {
        if (!r.ok) throw Error("贴图加载失败");
        return r.arrayBuffer();
    });
    const response = await fetch("film.bin");
    if (!response.ok) throw Error("场景资源加载失败");
    const file = await new Response(response.body.pipeThrough(new DecompressionStream("gzip"))).arrayBuffer();
    const size = new DataView(file).getUint32(0, true);
    const index = JSON.parse(new TextDecoder().decode(new Uint8Array(file, 4, size)));
    const bytes = ([start, length]) => new Uint8Array(file, size + 4 + start, length);
    // libc++ references these WASI calls only on its error paths. No filesystem.
    const badFile = () => 8;
    const {instance} = await WebAssembly.instantiate(bytes(index.wasm), {
        wasi_snapshot_preview1: {fd_close: badFile, fd_seek: badFile, fd_write: badFile}
    });
    const api = instance.exports;
    api._initialize();
    const ptr = api.init();
    const table = () => new Uint32Array(api.memory.buffer, ptr, 48);
    const heap = (offset, length) => new Uint8Array(api.memory.buffer, offset, length);
    const initial = table();
    heap(initial[0], index.curves[1]).set(bytes(index.curves));
    heap(initial[1], index.cat[1]).set(bytes(index.cat));
    progress("编译光影");
    const programs = {};
    const compiled = {};
    function shader(name) {
        if (!compiled[name]) {
            const s = g.createShader(name === "world" || name === "full" ? g.VERTEX_SHADER : g.FRAGMENT_SHADER);
            const source = index.shaders[name];
            g.shaderSource(s, clip ? source.replace("#version 300 es",
                "#version 300 es\n#define ZERO_TO_ONE") : source);
            g.compileShader(s);
            compiled[name] = s;
        }
        return compiled[name];
    }
    for (const name of Object.keys(index.shaders)) {
        if (name === "world" || name === "full") continue;
        const p = g.createProgram();
        g.attachShader(p, shader(["shadow","reflection","surface"].includes(name) ? "world" : "full"));
        g.attachShader(p, shader(name));
        g.linkProgram(p);
        programs[name] = {p};
    }
    const images = {}, atlas = await textures;
    await Promise.all(Object.entries(index.maps).map(async ([name, span]) => {
        images[name] = await createImageBitmap(new Blob([new Uint8Array(atlas, ...span)], {type:"image/webp"}));
    }));
    for (const [name, s] of Object.entries(compiled)) {
        if (!g.getShaderParameter(s, g.COMPILE_STATUS)) throw Error(name + " " + g.getShaderInfoLog(s));
        g.deleteShader(s);
    }
    for (const [name, u] of Object.entries(programs)) {
        const p = u.p;
        if (!g.getProgramParameter(p, g.LINK_STATUS)) throw Error(name + " " + g.getProgramInfoLog(p));
        for (let j=0; j<g.getProgramParameter(p, g.ACTIVE_UNIFORMS); j++) {
            const key = g.getActiveUniform(p,j).name;
            u[key] = g.getUniformLocation(p, key);
        }
    }
    function use(name, maps={}) {
        const u = programs[name];
        g.useProgram(u.p);
        let unit = 0;
        for (const [key, tex] of Object.entries(maps)) {
            g.activeTexture(g.TEXTURE0 + unit);
            g.bindTexture(tex.target, tex.id);
            g.uniform1i(u[key], unit++);
        }
        return u;
    }
    const clamp = g.CLAMP_TO_EDGE, repeat = g.REPEAT, mirror = g.MIRRORED_REPEAT;
    function texture(w, h, internal, wrap=clamp, mip=false, layers=0, shadow=false) {
        const id = g.createTexture(), target = layers ? g.TEXTURE_2D_ARRAY : g.TEXTURE_2D;
        const count = mip ? Math.floor(Math.log2(Math.max(w,h)))+1 : 1;
        g.bindTexture(target,id);
        if (layers) g.texStorage3D(target,count,internal,w,h,layers);
        else g.texStorage2D(target,count,internal,w,h);
        const filter = (internal === g.DEPTH_COMPONENT24 || internal === g.DEPTH_COMPONENT32F) && !shadow ? g.NEAREST : g.LINEAR;
        g.texParameteri(target,g.TEXTURE_MAG_FILTER,filter);
        g.texParameteri(target,g.TEXTURE_MIN_FILTER,mip ? g.LINEAR_MIPMAP_LINEAR : filter);
        g.texParameteri(target,g.TEXTURE_WRAP_S,wrap);
        g.texParameteri(target,g.TEXTURE_WRAP_T,wrap);
        if (shadow) {
            g.texParameteri(target,g.TEXTURE_COMPARE_MODE,g.COMPARE_REF_TO_TEXTURE);
            g.texParameteri(target,g.TEXTURE_COMPARE_FUNC,g.LEQUAL);
        }
        return {w,h,target,id};
    }
    function mips(t) {
        g.bindTexture(t.target,t.id);
        g.generateMipmap(t.target);
        return t;
    }
    function target(w,h,internal=format,depth=false) {
        const fb = g.createFramebuffer();
        g.bindFramebuffer(g.FRAMEBUFFER,fb);
        const color = internal && texture(w,h,internal);
        if (color) g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,g.TEXTURE_2D,color.id,0);
        else {
            g.drawBuffers([g.NONE]);
            g.readBuffer(g.NONE);
        }
        const z = depth && texture(w,h,color?depthFormat:g.DEPTH_COMPONENT24,clamp,false,0,!color);
        if (z) g.framebufferTexture2D(g.FRAMEBUFFER,g.DEPTH_ATTACHMENT,g.TEXTURE_2D,z.id,0);
        if (g.checkFramebufferStatus(g.FRAMEBUFFER)!==g.FRAMEBUFFER_COMPLETE) throw Error("GPU 渲染目标不可用");
        return {w,h,fb,color,z};
    }
    // Match the colour AND depth formats of the single-sample textures.
    // Post-processing reads both at the same coordinates after a single resolve.
    function multisample(w,h) {
        for (const samples of options) {
            const fb=g.createFramebuffer();
            g.bindFramebuffer(g.FRAMEBUFFER,fb);
            function attach(slot,fmt) {
                const rb=g.createRenderbuffer();
                g.bindRenderbuffer(g.RENDERBUFFER,rb);
                g.renderbufferStorageMultisample(g.RENDERBUFFER,samples,fmt,w,h);
                g.framebufferRenderbuffer(g.FRAMEBUFFER,slot,g.RENDERBUFFER,rb);
                return rb;
            }
            const color=attach(g.COLOR_ATTACHMENT0,format);
            const z=attach(g.DEPTH_ATTACHMENT,depthFormat);
            const target={fb,w,h,color,z,samples};
            if (g.checkFramebufferStatus(g.FRAMEBUFFER)===g.FRAMEBUFFER_COMPLETE)
                return target;
            release(target);
        }
        return null;
    }
    function release(t) {
        if (!t) return;
        g.deleteFramebuffer(t.fb);
        for (const attachment of [t.color,t.z]) {
            if (!attachment) continue;
            if (t.samples) g.deleteRenderbuffer(attachment);
            else g.deleteTexture(attachment.id);
        }
    }
    function resolveScene() {
        if (!ms) return;
        const {w,h}=scene;
        g.bindFramebuffer(g.DRAW_FRAMEBUFFER,scene.fb);
        g.blitFramebuffer(0,0,w,h,0,0,w,h,g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT,g.NEAREST);
        g.invalidateFramebuffer(g.READ_FRAMEBUFFER,[g.COLOR_ATTACHMENT0,g.DEPTH_ATTACHMENT]);
        g.bindFramebuffer(g.FRAMEBUFFER,scene.fb);
    }
    function begin(t) {
        g.bindFramebuffer(g.FRAMEBUFFER, t ? t.fb : null);
        g.viewport(0,0,t ? t.w : canvas.width,t ? t.h : canvas.height);
    }
    function quad() {
        g.bindVertexArray(null);
        g.drawArrays(g.TRIANGLES,0,3);
    }
    progress("重建材质");
    const ctx = document.createElement("canvas").getContext("2d", {alpha:false});
    function resample(name,w,h) {
        ctx.canvas.width=w;
        ctx.canvas.height=h;
        ctx.imageSmoothingQuality="high";
        ctx.drawImage(images[name],0,0,w,h);
        images[name].close();
        return ctx.canvas;
    }
    function image(name, wrap=mirror, w=images[name].width, h=images[name].height) {
        const t=texture(w,h,g.RGBA8,wrap,true);
        const src=resample(name,w,h);
        if (name==="Tabby") {
            for (const [key,im] of Object.entries(images)) {
                if (!/^\d+$/.test(key)) continue;
                ctx.drawImage(im, (key%32)*w/32, Math.floor(key/32)*h/32, w/32,h/32);
                im.close();
            }
        }
        if (name.startsWith("sky")) g.texParameteri(t.target,g.TEXTURE_WRAP_T,clamp);
        g.texSubImage2D(t.target,0,0,0,g.RGBA,g.UNSIGNED_BYTE,src);
        return mips(t);
    }
    const baker=g.createFramebuffer();
    function emboss(src) {
        const t=texture(src.w,src.h,g.RGBA8,mirror,true);
        g.bindFramebuffer(g.FRAMEBUFFER,baker);
        g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,t.target,t.id,0);
        g.viewport(0,0,t.w,t.h);
        use("emboss",{src});
        quad();
        return mips(t);
    }
    const sky={day:image("sky0",repeat),dusk:image("sky1",repeat)};
    const fur=image("Tabby",mirror,small?1024:2048,small?1024:2048);
    const fishBase=image("Koi");
    const maps={...sky,fishBase,fur,fishNormal:emboss(fishBase),furNormal:emboss(fur),
        terrain:image("Rice",repeat), enamelMap:image("Basin")};
    const coarse=texture(512,512,g.RGBA8,repeat,false,8);
    for (let j=0;j<8;j++)
        g.texSubImage3D(coarse.target,0,0,0,j,512,512,1,g.RGBA,g.UNSIGNED_BYTE,resample("Diffuse"+j,512,512));
    ctx.canvas.width=ctx.canvas.height=1;
    const edge=small?512:1024;
    maps.albedo=texture(edge,edge,g.RGBA8,repeat,true,8);
    maps.normals=texture(edge,edge,g.RGBA8,repeat,true,8);
    const mat=use("materials",{coarse});
    g.uniform1f(mat.size,edge);
    g.viewport(0,0,edge,edge);
    g.drawBuffers([g.COLOR_ATTACHMENT0,g.COLOR_ATTACHMENT1]);
    for (let j=0;j<8;j++) {
        g.framebufferTextureLayer(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,maps.albedo.id,0,j);
        g.framebufferTextureLayer(g.FRAMEBUFFER,g.COLOR_ATTACHMENT1,maps.normals.id,0,j);
        g.uniform1f(mat.j,j);
        quad();
    }
    g.deleteFramebuffer(baker);
    g.deleteTexture(coarse.id);
    mips(maps.albedo);
    mips(maps.normals);

    // Static meshes occupy attribute slots 0..2, instance transforms 3..7.
    function buffer(type, data) {
        const b=g.createBuffer();
        g.bindBuffer(type,b);
        if (data) g.bufferData(type,data,g.STATIC_DRAW);
        return b;
    }
    const frame=buffer(g.UNIFORM_BUFFER,416);
    g.bindBufferBase(g.UNIFORM_BUFFER,0,frame);
    const template=buffer(g.ARRAY_BUFFER,heap(initial[3],initial[4]*48));
    const indices=buffer(g.ELEMENT_ARRAY_BUFFER,heap(initial[5],initial[6]*2));
    function attributes(first,count,offset) {
        for (let i=0;i<count;i++) {
            g.enableVertexAttribArray(first+i);
            g.vertexAttribPointer(first+i,4,g.FLOAT,false,count*16,offset+16*i);
            g.vertexAttribDivisor(first+i,first?1:0);
        }
    }
    const batches=Array.from({length:6},(_,j)=>{
        const vao=g.createVertexArray();
        g.bindVertexArray(vao);
        const dynamic=buffer(g.ARRAY_BUFFER);
        if (j<4) {
            attributes(3,5,0);
            g.bindBuffer(g.ELEMENT_ARRAY_BUFFER,indices);
            g.bindBuffer(g.ARRAY_BUFFER,template);
        }
        attributes(0,3,0);
        return {vao,dynamic};
    });
    g.bindVertexArray(null);
    function upload(a) {
        g.bufferSubData(g.UNIFORM_BUFFER,0,heap(a[2],416));
        for (let j=0;j<6;j++) {
            const n=j===5?a[32]:a[18+3*j];
            if (!n) continue;
            g.bindBuffer(g.ARRAY_BUFFER,batches[j].dynamic);
            g.bufferData(g.ARRAY_BUFFER,heap(j===5?a[31]:a[17+3*j],n*(j<4?80:48)),g.STREAM_DRAW);
        }
    }
    const shadowSize=small?1536:3072;
    const shadow=target(shadowSize,shadowSize,0,true);
    const empty=texture(1,1,g.RGBA8);
    let probe=empty;
    let ms,scene,water,ao,smallA,smallB,tinyA,tinyB,through,graded,history,next;
    const previous=new Float32Array(16);
    let lastSample=-1, lastStyle=-1;
    function resize(width) {
        const w=16*Math.round(Math.max(320,Math.min(width,maxWidth))/16),h=w/16*9;
        if (scene && scene.w===w) return;
        for (const t of [ms,scene,water,ao,smallA,smallB,tinyA,tinyB,through,graded,history,next]) release(t);
        canvas.width=w;
        canvas.height=h;
        scene=target(w,h,format,true);
        ms=multisample(w,h);
        water=target(w>>1,h>>1,format,true);
        ao=target(w>>1,h>>1);
        smallA=target(w>>2,h>>2);
        smallB=target(w>>2,h>>2);
        tinyA=target(Math.floor(w/12),Math.floor(h/12));
        tinyB=target(tinyA.w,tinyA.h);
        through=target(w,h,g.RGBA8);
        graded=target(w,h,g.RGBA8);
        history=target(w,h,g.RGBA8);
        next=target(w,h,g.RGBA8);
        lastSample=-1;
    }
    function geometry(a,pass) {
        const sun=pass==="shadow", reflect=pass==="reflection";
        const t=sun?shadow:reflect?water:(ms||scene);
        begin(t);
        g.clearDepth(sun?1:0);
        g.clear(g.DEPTH_BUFFER_BIT);
        if (!sun) {
            use("background",sky);
            quad();
        }
        const u=use(pass,sun||reflect?{}:{...maps,shadows:shadow.z,probe,reflected:a[15]?water.color:empty});
        if (pass==="surface") g.uniform2f(u.resolution,t.w,t.h);
        g.enable(g.DEPTH_TEST);
        g.depthFunc(sun?g.LEQUAL:g.GREATER);
        const mode=reflect && a[15]===2?2:sun?1:0;
        for(let j=0;j<5;j++) {
            const regular=a[16+j*3],skip=reflect && a[15]===1?regular:0;
            const count=(reflect?a[18+j*3]:regular)-skip;
            if (!count) continue;
            const {vao,dynamic}=batches[j];
            g.bindVertexArray(vao);
            g.uniform2f(u.mode,j,mode);
            if(j===4) g.drawArrays(g.TRIANGLES,skip,count);
            else {
                // WebGL has no baseInstance. Rebase the appended reflection instances.
                if (a[15]===1) {
                    g.bindBuffer(g.ARRAY_BUFFER,dynamic);
                    attributes(3,5,skip*80);
                }
                g.drawElementsInstanced(g.TRIANGLES,a[8+2*j],g.UNSIGNED_SHORT,2*a[7+2*j],count);
            }
        }
        if (pass==="surface" && a[32]) {
            g.uniform2f(u.mode,4,0);
            g.enable(g.BLEND);
            g.blendFuncSeparate(g.SRC_ALPHA,g.ONE_MINUS_SRC_ALPHA,g.ZERO,g.ONE);
            g.bindVertexArray(batches[5].vao);
            g.drawArrays(g.TRIANGLES,0,a[32]);
            g.disable(g.BLEND);
        }
        g.disable(g.DEPTH_TEST);
    }
    function blur(input,out,x,y,high=0) {
        begin(out);
        const u=use("blur",{src:input.color});
        g.uniform4f(u.data,x/out.w,y/out.h,high,0);
        quad();
    }
    function render(sample,distance,opening,bake=false) {
        api.draw(sample,distance,bake?1:0);
        const a=table(); // Vector growth in the reactor can invalidate old heap views.
        upload(a);
        geometry(a,"shadow");
        if(a[15]) geometry(a,"reflection");
        geometry(a,"surface");
        resolveScene();
        if (bake) {
            probe=texture(scene.w,scene.h,format,mirror,true);
            g.copyTexSubImage2D(probe.target,0,0,0,0,0,scene.w,scene.h);
            mips(probe);
            return;
        }
        begin(ao);
        use("illumination",{depth:scene.z,shadowZ:shadow.z});
        quad();
        blur(scene,smallA,1,0,1);
        blur(smallA,smallB,0,1);
        blur(smallB,tinyA,1.4,0);
        blur(tinyA,tinyB,0,1.4);
        const inner=distance<0;
        begin(inner?through:graded);
        const u=use("finish",{scene:scene.color,glow:smallB.color,halo:tinyB.color,depth:scene.z,
            ambient:ao.color,pigment:maps.albedo,inside:inner?empty:through.color});
        g.uniform1i(u.present,0);
        g.uniform1f(u.opening,opening);
        quad();
    }
    function present(sample,opening,continuous) {
        const lens=new Float32Array(api.memory.buffer,table()[2],34);
        const style=lens[33];
        const reuse=continuous && lastSample>=0 && sample>lastSample && sample-lastSample<=3200
            && style===lastStyle && !opening;
        begin(next);
        const u=use("resolve",{graded:graded.color,depth:scene.z,history:history.color});
        g.uniform1i(u.reuse,reuse?1:0);
        g.uniform4fv(u["previous[0]"],previous);
        g.uniform1f(u.spatial, ms ? (ms.samples === 4 ? .36 : .48) : .82);
        quad();
        [history,next]=[next,history];
        previous.set(lens.subarray(0,16));
        lastSample=opening?-1:sample;
        lastStyle=style;

        begin(null);
        const output=use("display",{imageIn:history.color});
        g.uniform1i(output.present,1);
        quad();
    }
    progress("校准镜头");
    const pixels=Math.max(innerWidth,innerHeight)*devicePixelRatio;
    resize(Math.max(small?960:1600,pixels));
    render(243000,0,0,true);
    if (g.getError()!==g.NO_ERROR) throw Error("GPU 初始化失败");
    // Pre-roll the three optical passages on the same sample boundaries as Metal.
    const entries=[[2831883,.61,.24],[2920168,1.11,4.3],[4067952,.61,1.68]];
    function draw(seconds,continuous=false) {
        const sample=Math.min(7199999,Math.max(0,Math.round(seconds*48000)));
        let opening=0;
        for(const [entry,duration,dolly] of entries) {
            const q=(entry-sample)/(48000*duration);
            if(q>0 && q<1) {
                render(entry,-dolly*q*q,0);
                opening=1-q;
            }
        }
        render(sample,0,opening);
        present(sample,opening,continuous);
    }
    return {draw,resize,maxWidth,get samples() {return ms?.samples||1}};
}
