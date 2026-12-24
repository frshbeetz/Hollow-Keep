#!/usr/bin/env python3
"""Encode existing Lab 004 PCM headers, no new music or sample material."""
import re, pathlib, sys, math
STEP=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
ADJ=[-1,-1,-1,-1,2,4,6,8]
def encode(x):
    result=bytearray(); err=power=0; peak=0; index=0
    for start in range(0,len(x),256):
        chunk=x[start:start+256]; pred=chunk[0]
        result+=int(pred).to_bytes(2,'little',signed=True)+bytes([index,0])
        q=[]
        for s in chunk[1:]:
            step=STEP[index]; delta=s-pred; code=8 if delta<0 else 0; mag=abs(delta)
            diff=step>>3
            for bit in (4,2,1):
                test=step>>(2-(bit.bit_length()-1))
                if mag>=test: code|=bit; mag-=test; diff+=test
            pred=max(-32768,min(32767,pred+(-diff if code&8 else diff)))
            index=max(0,min(88,index+ADJ[code&7]))
            q.append(code); err+=(s-pred)**2; peak=max(peak,abs(s-pred))
        q += [0]*(256-len(q)); result+=bytes(q[i]|(q[i+1]<<4) for i in range(0,256,2))
        power+=sum(s*s for s in chunk)
    return result,10*math.log10(power/max(1,err)),peak
def main():
    src=pathlib.Path(sys.argv[1]); dst=pathlib.Path(sys.argv[2])
    contents='\n'.join((src/f).read_text() for f in ['SamplePCM.h','SampleBank.h','ThemePCM.h'])
    clips=[('doorPCM','Door',0),('swordPCM','Sword',0),('spellPCM','Magic',0),('ambiencePCM','Dungeon ambience',1),('SamplePCM','Original knocks',0),('themePCM','Greyhaven startup theme',2)]
    lines=['#pragma once','#include "AudioEngine.h"','// Flash-resident IMA ADPCM; independent 256-frame blocks, 132 bytes/block.']
    entries=[]; total=frames=0
    for i,(var,name,bus) in enumerate(clips):
        s=re.search(r'\b'+var+r'\s*\[[^\]]*\]\s*=\s*\{([^}]+)\}',contents).group(1)
        x=list(map(int,re.findall(r'-?\d+',s))); data,snr,peak=encode(x)
        lines.append(f'static const uint8_t clip{i}[] = {{')
        lines.extend('  '+','.join(map(str,data[j:j+24]))+',' for j in range(0,len(data),24)); lines.append('};')
        entries.append(f'  {{"{name}",clip{i},sizeof(clip{i}),{len(x)},lab::Bus({bus}),nullptr}},')
        print(f'{name}: {len(x)} frames, PCM {2*len(x)} B, ADPCM {len(data)} B, SNR {snr:.2f} dB, peak error {peak}')
        total+=len(data);frames+=len(x)
    lines+=['static constexpr lab::Clip clips[]={']+entries+['};',f'static constexpr size_t AssetBytes={total};',f'static constexpr size_t OriginalPCMBytes={frames*2};','static_assert(AssetBytes <= 1024*1024,"Sample budget exceeded");']
    dst.write_text('\n'.join(lines)+'\n')
    print(f'Total: {frames/16000:.1f} s, {frames*2} -> {total} B ({100*total/(2*frames):.2f}% of PCM, {100*total/1048576:.2f}% of budget)')
if __name__=='__main__': main()
