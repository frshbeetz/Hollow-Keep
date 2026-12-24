#!/usr/bin/env python3
import pathlib, array, sys, math, subprocess
from encode_bank import encode
ROOT=pathlib.Path(__file__).resolve().parent.parent
names=['shop','inn','temple','guild','hearth','encounter','lever','stairs','elevator','slot','chest','trap','victory','dungeon','townmusic','arrow','miss','fountain','stone','potion','crystal']
header=['#pragma once','#include "SpellBank.h"','// Original Sound-generated release cues. 16 kHz mono, 256-frame IMA ADPCM blocks.']
entries=[];total=frames=0
for i,n in enumerate(names):
    raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(ROOT/'tools'/'audio_sources'/f'{n}.wav'),'-ac','1','-ar','16000','-f','s16le','-'])
    x=array.array('h');x.frombytes(raw)
    if sys.byteorder!='little':x.byteswap()
    peak=max(map(abs,x));assert peak>100
    y=[round(v*26213/peak) for v in x]
    # Longer natural fades for background tracks only; no fabricated content.
    edge=1600 if n in ('dungeon','townmusic') else 80
    for j in range(edge):
        y[j]=round(y[j]*j/edge);y[-1-j]=round(y[-1-j]*j/edge)
    d,snr,err=encode(y)
    header.append(f'static const uint8_t gameClip{i}[]={{')
    header.extend('  '+','.join(map(str,d[j:j+24]))+',' for j in range(0,len(d),24));header.append('};')
    b='Ambience' if n=='dungeon' else 'Music' if n=='townmusic' else 'Effects'
    entries.append(f'  {{"{n}",gameClip{i},sizeof(gameClip{i}),{len(y)},lab::{b},nullptr}},')
    rms=math.sqrt(sum(v*v for v in y)/len(y))
    tail=math.sqrt(sum(v*v for v in y[-1600:])/1600)
    print(f'{n}: {len(y)/16000:.2f}s, peak {max(map(abs,y))}, RMS {rms:.0f}, last 100ms RMS {tail:.0f}, ADPCM {len(d)} B, SNR {snr:.2f} dB, max error {err}')
    total+=len(d);frames+=len(y)
header+=['enum GameClipId { ShopClip,InnClip,TempleClip,GuildClip,HearthClip,EncounterClip,LeverClip,StairsClip,LiftClip,SlotClip,ChestClip,TrapClip,VictoryClip,DungeonClip,TownMusicClip,ArrowClip,MissClip,FountainClip,StoneClip,PotionClip,CrystalClip };','static constexpr lab::Clip gameClips[]={']+entries+['};',f'static constexpr size_t GameAssetBytes={total};','static constexpr size_t AllAudioBytes=AssetBytes+SpellAssetBytes+GameAssetBytes;','static_assert(AllAudioBytes<=1536*1024,"Audio sample budget exceeded");']
(ROOT/'HollowKeep_Native_029'/'GameAudioBank.h').write_text('\n'.join(header)+'\n')
print(f'New: {frames/16000:.1f}s / {total} B. Total: {total+390588} bytes / 1572864 budget.')
