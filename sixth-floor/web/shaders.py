# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT
"""Translate the demo's restricted Metal dialect, keeping one source of shading math."""
import re
from pathlib import Path

source = Path('art/scene.metal').read_text()


def section(start, end):
    a = source.index(start)
    return source[a:source.index(end, a + 1)]


def body(name):
    # Extract a Metal entry point without its resource bindings.
    start = source.index('{', source.index(name))
    return source[start + 1:source.index('\n}', start)]


def textures(s):
    # Sample coordinates can contain nested constructors with commas.
    while True:
        match = re.search(r'\b(\w+)\.(sample_compare|sample|read)\(', s)
        if not match:
            return s
        name, op = match.groups()
        args, level, start = [], 0, match.end()
        for i in range(start, len(s)):
            ch = s[i]
            if not level and ch in ',)':
                args.append(s[start:i].strip())
                start = i + 1
                if ch == ')':
                    break
            level += (ch == '(') - (ch == ')')
        if op == 'read':
            assert name == 'depth'
            value = '(texture(depth, ' + args[0] + ' / vec2(1920.,1080.)).r / depthScale())'
        elif op == 'sample_compare':
            value = f'texture({name}, vec3({args[1]}, {args[2]}))'
        else:
            uv = args[1]
            tail = args[2:]
            if name in ['coarse', 'albedo', 'normals', 'pigment']:
                uv = f'vec3({uv}, {tail.pop(0)})'
            if not tail:
                value = f'texture({name}, {uv})'
            elif tail[0].startswith('level('):
                value = f'textureLod({name}, {uv}, {tail[0][6:-1]})'
            else:
                assert tail == ['gradient2d(dx, dy)']
                value = f'textureGrad({name}, {uv}, dx, dy)'
        s = s[:match.start()] + value + s[i+1:]


def translate(s):
    s = re.sub(r'//[^\n]*|constexpr sampler [^;]*;', '', s)
    s = s.replace(', constant Frame& f', '').replace(', texture2d<half> day, texture2d<half> dusk', '')
    s = s.replace('depth2d<float> shadows, ', '').replace('penumbra(shadows, ', 'penumbra(')
    s = s.replace(', f, day, dusk,', ',').replace(', f)', ')')
    s = s.replace(', depth2d<float> depth,', ',').replace(', depth,', ',')
    s = s.replace('in.pos.xy / float2(1920, 1080)', '(gl_FragCoord.xy / resolution)')
    s = s.replace('2. * floor(in.pos.xy) + .5', 'vUV * vec2(1920.,1080.)')
    s = s.replace('in.pos.xy', 'vUV * vec2(1920.,1080.)').replace('in.uv', 'vUV')
    s = re.sub(r'\bin\.(\w+)', r'v_\1', s)
    s = s.replace('int m = int(v_tint.w + .5) & 31;', 'float m = mod(floor(v_tint.w + .5),32.);')
    s = s.replace('uint j =', 'float j =').replace('for (int ', 'for (float ')
    s = s.replace('float(k % 3)', 'mod(k, 3.)').replace('float(k / 3)', 'floor(k / 3.)')
    s = s.replace('discard_fragment()', 'discard')
    # Integrate unresolved water ripples toward their mean. Broaden the
    # specular lobe as the normal distribution widens over a pixel.
    s = s.replace('float w = noise(waves) + .37 * noise(waves * 3.4 - t);', '''
        float footprint = length(fwidth(waves));
        float roughWater = smoothstep(.28,1.6,footprint);
        float w = mix(noise(waves),.5,roughWater)
              + .37 * mix(noise(waves * 3.4 - t),.5,smoothstep(.09,.58,footprint));''')
    s = s.replace('pow(saturate(dot(rr, key)), 175.) * 7 * shadow',
                  'pow(saturate(dot(rr,key)),mix(175.,61.,roughWater)) * mix(7.,2.44,roughWater) * shadow')
    # Match the shadow footprint to the actual atlas on small GPUs.
    s = s.replace('/ 3072.', '/ float(textureSize(shadows, int(0.)).x)')
    # A mostly fixed fine grain leaves the woodcut hatch visible during motion.
    s = s.replace('hash(px + fract(t) * 311.) - .5',
                  'mix(hash(floor(px)), hash(px + fract(t) * 311.), .22) - .5')
    s = re.sub(r'\b(?:half|float|uint)([234])\b', r'vec\1', textures(s))
    s = re.sub(r'\bhalf\b', 'float', s)
    # GLSL ES requires explicit float operands. Keep scientific notation intact.
    s = re.sub(r'(?<![\w.])(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?[fh]?(?![\w.])',
               lambda m: m[1] + (m[2] or ('' if '.' in m[1] else '.')), s)
    s = s.replace('shafts[i]', 'shafts[int(i)]').replace('shafts[8.]', 'shafts[8]')
    s = s.replace('dfdx', 'dFdx').replace('dfdy', 'dFdy').replace('rsqrt', 'inversesqrt')
    s = re.sub(r'\bpatch\b', 'fieldPatch', s.replace('atan2', 'atan'))
    return s


header = '''#version 300 es
// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp sampler2DArray;
precision highp sampler2DShadow;
#define saturate(x) clamp((x),0.,1.)
'''
frame = 'layout(std140) uniform Frame {' + body('struct Frame').replace('float4','vec4') + ' \n} f;\n'
frame += '''
// Reverse Z needs a zero-to-one clip volume to keep distant details. On
// older GL implementations move the near plane out only for wide shots.
float depthScale(){
#ifdef ZERO_TO_ONE
    return 1.;
#else
    return clamp(f.shadowC.w * 2.,1.,32.);
#endif
}
'''
vary = 'centroid out vec3 v_world,v_n,v_localpos; centroid out vec4 v_tint; centroid out vec2 v_tex;\n'
sun = translate(section('float3 sunspace', 'vertex Geo'))
noise = translate(section('float hash(', 'constexpr sampler pano'))
sky = 'uniform sampler2D day,dusk;\n' + translate(section('float3 atmosphere(', 'fragment half4 background'))
vertex = body('vertex Geo worldVS').split('return {clip')[0]
vertex = vertex.replace('Vertex pt = pts[i];', '').replace('Instance b = inst[j];', '')
vertex = re.sub(r'(?<![\w.])b\.', 'i_', vertex.replace('pt.', 'a_'))
world = header + frame + vary + sun + '''
layout(location=0) in vec4 a_p;
layout(location=1) in vec4 a_n;
layout(location=2) in vec4 a_tint;
layout(location=3) in vec4 i_a;
layout(location=4) in vec4 i_b;
layout(location=5) in vec4 i_c;
layout(location=6) in vec4 i_p;
layout(location=7) in vec4 i_tint;
uniform vec2 mode;
void main(){
''' + translate(vertex) + '''
    v_world=p;
    v_n=normalize(n + vec3(1e-12));
    v_localpos=localp;
    v_tint=tint;
    v_tex=vec2(a_p.w,a_n.w);
    // Store logical top at GL row zero. Flip only when presenting to the canvas.
    if (mode.y != 1.) clip.z *= depthScale();
#ifndef ZERO_TO_ONE
    clip.z=clip.z*2.-clip.w;
#endif
    gl_Position=vec4(clip.x,-clip.y,clip.z,clip.w);
}
'''
full = header + '''
out vec2 vUV;
uniform bool present;
void main(){
    vUV=vec2(gl_VertexID==1?2.:0., gl_VertexID==2?2.:0.);
    vec2 p=vUV*2.-1.;
    gl_Position=vec4(p.x,present?-p.y:p.y,0.,1.);
}
'''


def fragment(name, extras='', geom=False):
    io = vary.replace('out ', 'in ') if geom else 'in vec2 vUV;\n'
    return header + frame + io + extras + '\nout vec4 result;\nvec4 shade(){\n' + translate(
        body('fragment half4 ' + name + '(')) + '\n}\nvoid main(){result=shade();}\n'


# Compute passes become framebuffer draws, one per texture layer.
mat = body('kernel void materials')
constants = ''
for ty, name, values in re.findall(r'constexpr (float2?) (\w+)\[8\] = \{([^;]*)\};', mat):
    ty = ty.replace('float2','vec2')
    values = values.replace('{','vec2(').replace('}',')')
    constants += f'const {ty} {name}[8]={ty}[8]({values});\n'
mat = mat[mat.index('float2 pos'):].replace('float2(p.xy) + .5','gl_FragCoord.xy')
mat = mat.replace('float(albedo.get_width())','size').replace('[j]', '[int(j)]')
mat = re.sub(r'(\w+)\.write\((.*), p.xy, j\);', r'\1=\2;', mat)
materials = header + noise + constants + '''
uniform sampler2DArray coarse;
uniform float j,size;
layout(location=0) out vec4 albedo;
layout(location=1) out vec4 detail;
void main(){
''' + translate(mat) + '\n}'
emboss = header + '''
uniform sampler2D src;
out vec4 result;
float heightAt(ivec2 p){
    vec3 c=texelFetch(src,clamp(p,ivec2(0),textureSize(src,0)-1),0).rgb;
    return dot(c,vec3(.28,.56,.16));
}
void main(){
    ivec2 p=ivec2(gl_FragCoord.xy);
    vec2 d=vec2(0.);
    for(int j=0;j<2;++j){
        ivec2 k=ivec2(1+j*2,0);
        d+=vec2(heightAt(p-k)-heightAt(p+k),heightAt(p-k.yx)-heightAt(p+k.yx))*(j>0?.54:1.5);
    }
    result=vec4(.5+.5*normalize(vec3(d,1.)),saturate(2.8*length(d)));
}
'''

shaders = dict(world=world, full=full, materials=materials, emboss=emboss,
    shadow=header+'void main(){}',
    background=fragment('background', noise+sky),
    reflection=fragment('reflection', geom=True),
    surface=fragment('surface', '''
uniform vec2 resolution;
uniform sampler2DShadow shadows;
uniform sampler2DArray albedo,normals;
uniform sampler2D reflected,probe,fishBase,fishNormal,fur,furNormal,terrain,enamelMap;
''' + sun + noise + sky + translate(section('float penumbra','float reliefHeight') +
                                   section('float3 microNormal','fragment half4 surface')), True),
    blur=fragment('blur', 'uniform sampler2D src;\nuniform vec4 data;\n'),
    illumination=fragment('illumination','uniform sampler2D depth;\nuniform sampler2DShadow shadowZ;\n'
                          + sun + noise + translate(section('float3 rayPoint','fragment half4 illumination'))),
    finish=fragment('finish', '''
uniform float opening;
uniform sampler2D inside,scene,glow,halo,depth,ambient;
uniform sampler2DArray pigment;
''' + noise + translate(section('float ink(', 'fragment half4 finish'))))


shaders['resolve'] = header + frame + Path('web/resolve.glsl').read_text()
shaders['display'] = header + '''
uniform sampler2D imageIn;
in vec2 vUV;
out vec4 result;
void main(){result=vec4(texture(imageIn,vUV).rgb,1.);}
'''
