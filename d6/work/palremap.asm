.386
.model flat

.data
blueStep        dd 0
redStep         dd 0
greenStep       dd 0
levelsLeft      dd 0
tintBlue        dd 0
tintGreen       dd 0
tintRed         dd 0
colorsLeft      dd 0
baseBlue        dd 0
baseGreen       dd 0
baseRed         dd 0
startBlue       dd 0
startGreen      dd 0
startRed        dd 0
tintWeight      dd 0
baseWeight      dd 0
fullLight       dd 31

.code
public asm_PalRemap565_, asm_PalRemap555_

scale_channel macro channel, weight
        imul channel,weight
        shr channel,8
endm

store_rgb macro greenBits
        if greenBits eq 5
                xor eax,eax
        endif
        shld eax,edx,5
        shld eax,ecx,greenBits
        shld eax,ebx,5
        mov [edi],ax
endm

remap_palette macro greenDown, redDown, greenMask, greenBits
        local advance_color, expand_color, write_level
        pushad
        mov esi,eax
        mov eax,edx
        and ebx,0ffh
        mov tintWeight,ebx
        mov ecx,255
        sub ecx,ebx
        mov baseWeight,ecx
        mov ebx,eax
        mov ecx,eax
        mov edx,eax
        shr ecx,8
        shr edx,16
        and ebx,0ffh
        and ecx,0ffh
        and edx,0ffh
        scale_channel ebx,tintWeight
        scale_channel ecx,tintWeight
        scale_channel edx,tintWeight
        mov tintBlue,ebx
        mov tintGreen,ecx
        mov tintRed,edx
        mov colorsLeft,256
        mov edi,esi
        add edi,31*512
        jmp expand_color
advance_color:
        add edi,512
        add esi,2
        add edi,2
expand_color:
        mov ax,[edi]
        mov edi,esi
        mov ebx,eax
        mov ecx,eax
        mov edx,eax
        shl ebx,3
        shr ecx,greenDown
        shr edx,redDown
        and ebx,0f8h
        and ecx,greenMask
        and edx,0f8h
        mov baseBlue,ebx
        mov baseGreen,ecx
        mov baseRed,edx
        scale_channel ebx,baseWeight
        scale_channel ecx,baseWeight
        scale_channel edx,baseWeight
        add ebx,tintBlue
        add ecx,tintGreen
        add edx,tintRed
        mov startBlue,ebx
        mov startGreen,ecx
        mov startRed,edx
        mov ebx,baseBlue
        mov ecx,baseGreen
        mov edx,baseRed
        sub ebx,startBlue
        sub ecx,startGreen
        sub edx,startRed
        shl ebx,19
        shl ecx,19
        shl edx,19
        mov blueStep,ebx
        mov greenStep,ecx
        mov redStep,edx
        mov ebx,startBlue
        mov ecx,startGreen
        mov edx,startRed
        shl ebx,24
        shl ecx,24
        shl edx,24
        store_rgb greenBits
        mov levelsLeft,30
write_level:
        add edi,512
        add ebx,blueStep
        add ecx,greenStep
        add edx,redStep
        store_rgb greenBits
        dec levelsLeft
        jnz write_level
        dec colorsLeft
        jnz advance_color
        popad
        ret
endm

asm_PalRemap565_ proc near
        remap_palette 3,8,0fch,6
asm_PalRemap565_ endp

asm_PalRemap555_ proc near
        remap_palette 2,7,0f8h,5
asm_PalRemap555_ endp
end
