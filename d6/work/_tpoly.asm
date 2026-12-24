.386
.387
.model flat
extrn _gPal16:dword
.data
blocks_remaining dd 0
pixels_remaining dd 0
                 dd 0
sprite_integer_step dd 0
sprite_fraction_step dd 0
                 dd 0
                 dd 45000000h, 3f800000h
span_cw dw 0
saved_cw dw 0
u_step dd 0
v_step dd 0
.code
include perspect.inc
public asm_SpriteScanline_, asm_TerrainScanline_
public asm_TerrainStipleEvenScanline_, asm_TerrainStipleOddScanline_

step_scanline_row macro
        local same_row
        test ah,80h
        je near ptr same_row
        add esi,[esp+20h]
        and ah,7fh
same_row:
endm

terrain_pixel macro col,draw
if draw
        movzx ecx,byte ptr [esi]
        mov cx,[ebp+ecx*2]
endif
        add eax,ebx
        adc esi,edx
if draw
        mov [edi+2*col],cx
endif
        step_scanline_row
endm

sprite_pixel macro col,first
        local transparent
if first
        xor ecx,ecx
        mov cl,[esi]
else
        movzx ecx,byte ptr [esi]
endif
        or ecx,ecx
        je near ptr transparent
        mov cx,[ebp+ecx*2]
        mov [edi+2*col],cx
        mov [ebx+2*col],dx
transparent:
        add eax,sprite_fraction_step
        adc esi,sprite_integer_step
        step_scanline_row
endm

scanline macro sprite,draw_even,draw_odd
        local block_start,block_test,light_low,light_ready,tail_start,tail_pixel,done
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov edi,[esp+24h]
        mov esi,[esp+28h]
        and edx,0ffffh
        shl edx,16
        and eax,0ffffh
        sar eax,1
        or eax,edx
        mov edx,ebx
        sar edx,16
        imul edx,[esp+20h]
        mov ebp,ecx
        sar ebp,16
        add edx,ebp
if sprite
        mov sprite_integer_step,edx
endif
        shl ecx,16
        and ecx,0ffff0000h
        and ebx,0ffffh
        sar ebx,1
        or ebx,ecx
if sprite
        mov sprite_fraction_step,ebx
        mov ebx,[esp+30h]
        mov edx,[esp+34h]
endif
        mov ebp,[esp+1ch]
        mov pixels_remaining,ebp
        shr ebp,3
        mov blocks_remaining,ebp
        mov ecx,blocks_remaining
        mov ebp,[esp+2ch]
block_start:
ife sprite
        cmp ebp,200000h
        jl near ptr light_low
        mov ebp,1f0000h
        jmp near ptr light_ready
light_low:
        cmp ebp,0
        jge near ptr light_ready
        xor ebp,ebp
light_ready:
        shr ebp,16
endif
        shl ebp,9
        add ebp,_gPal16
block_test:
        or ecx,ecx
        je near ptr tail_start
        mov blocks_remaining,ecx
if sprite
        sprite_pixel 0,1
        sprite_pixel 1,0
        sprite_pixel 2,0
        sprite_pixel 3,0
        sprite_pixel 4,0
        sprite_pixel 5,0
        sprite_pixel 6,0
        sprite_pixel 7,0
else
        terrain_pixel 0,draw_even
        terrain_pixel 1,draw_odd
        terrain_pixel 2,draw_even
        terrain_pixel 3,draw_odd
        terrain_pixel 4,draw_even
        terrain_pixel 5,draw_odd
        terrain_pixel 6,draw_even
        terrain_pixel 7,draw_odd
endif
        add edi,16
if sprite
        add ebx,16
else
        mov ebp,[esp+2ch]
        add ebp,[esp+30h]
        mov [esp+2ch],ebp
endif
        mov ecx,blocks_remaining
        dec ecx
if sprite
        jmp block_test
else
        jmp block_start
endif
tail_start:
        mov ecx,pixels_remaining
        and ecx,7
tail_pixel:
        or ecx,ecx
        je near ptr done
        mov pixels_remaining,ecx
if sprite
        sprite_pixel 0,0
else
        terrain_pixel 0,draw_even
endif
        inc edi
        inc edi
if sprite
        inc ebx
        inc ebx
endif
        mov ecx,pixels_remaining
        dec ecx
if draw_even ne draw_odd
        or ecx,ecx
        je near ptr done
        mov pixels_remaining,ecx
        terrain_pixel 0,draw_odd
        inc edi
        inc edi
        mov ecx,pixels_remaining
        dec ecx
endif
        jmp tail_pixel
done:
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
if sprite
        ret 1ch
else
        ret 18h
endif
endm

asm_SpriteScanline_ proc near
        scanline 1,1,1
asm_SpriteScanline_ endp
asm_TerrainScanline_ proc near
        scanline 0,1,1
asm_TerrainScanline_ endp

public asm_PerspectiveScanline88_, asm_PerspectiveScanline78_, asm_PerspectiveScanline79_
asm_PerspectiveScanline88_ proc near
        perspective_span 8,0ffh,0ffh
asm_PerspectiveScanline88_ endp
asm_PerspectiveScanline78_ proc near
        perspective_span 7,07fh,0ffh
asm_PerspectiveScanline78_ endp
asm_PerspectiveScanline79_ proc near
        perspective_span 7,07fh,01ffh
asm_PerspectiveScanline79_ endp

asm_TerrainStipleEvenScanline_ proc near
        scanline 0,1,0
asm_TerrainStipleEvenScanline_ endp
asm_TerrainStipleOddScanline_ proc near
        scanline 0,0,1
asm_TerrainStipleOddScanline_ endp
end
