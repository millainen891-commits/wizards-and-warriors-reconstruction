.386
.387
.model flat

extrn _gPal16:dword

.data
fraction_step dd 0
unused_scale dd 0.15

.code
public Poly_TexSpanA_256_, Poly_TexSpanA_512_

texture         equ -54h
palette_row     equ -50h
integer_step    equ -40h
block_scale     equ -24h
fixed_scale     equ -20h
u_fixed         equ -1ch
v_fixed         equ -18h
u_step          equ -14h
v_step          equ -10h
u_over_z        equ 18h
v_over_z        equ 1ch
inv_z           equ 20h
u_block_step    equ 24h
v_block_step    equ 28h
z_block_step    equ 2ch
u_end           equ 30h
v_end           equ 34h
z_end           equ 38h
tail_count      equ 3ch
block_count     equ 40h
u_origin        equ 44h
v_origin        equ 48h
light_step      equ 4ch
light           equ 50h

project_next macro paletted
        fld st(0)
        fmul st,st(2)
if paletted
        fadd dword ptr [ebp+v_origin]
endif
        fxch st(1)
        fmul st,st(4)
if paletted
        fadd dword ptr [ebp+u_origin]
endif
endm

store_uv macro
        fld st(5)
        fmul dword ptr [ebp+fixed_scale]
        fistp dword ptr [ebp+u_fixed]
        fld st(6)
        fmul dword ptr [ebp+fixed_scale]
        fistp dword ptr [ebp+v_fixed]
endm

subtract_uv macro
        fsubr st(5),st
        fxch st(1)
        fsubr st(6),st
        fxch st(6)
endm

span_pixel macro col,paletted
        local same_row
if paletted
if col
        and ebp,0ffffh
endif
        xor eax,eax
        mov al,[esi+ebp]
        add ecx,fraction_step
        adc ebp,edx
        mov ax,[ebx+eax*2]
        mov [edi+2*col],ax
        test ch,80h
        jz short same_row
        add ebp,256
else
        mov al,[esi]
        add ecx,ebx
        adc esi,edx
        mov [edi+col],al
        test ch,80h
        jz short same_row
        add esi,512
endif
        and ch,7fh
same_row:
endm

perspective_span macro paletted,row_bits
        local block,tail,tail_ready,pixel,done
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        mov ebp,esp
        sub esp,54h
        mov dword ptr [ebp+texture],eax
        mov edi,edx
        mov dword ptr [ebp+block_scale],45800000h
        mov dword ptr [ebp+fixed_scale],47800000h
        mov ecx,dword ptr [ebp+block_count]
        fld dword ptr [ebp+v_over_z]
        fld dword ptr [ebp+u_over_z]
        fld dword ptr [ebp+inv_z]
        fld1
        fdiv st,st(1)
        fld st(0)
        fmul st,st(4)
if paletted
        fadd dword ptr [ebp+v_origin]
endif
        fxch st(1)
        fmul st,st(3)
if paletted
        fadd dword ptr [ebp+u_origin]
endif
        fstp st(5)
        fstp st(5)
        fadd dword ptr [ebp+z_block_step]
        fxch st(1)
        fadd dword ptr [ebp+u_block_step]
        fxch st(2)
        fadd dword ptr [ebp+v_block_step]
        fld1
        fdiv st,st(2)
        project_next paletted
        test ecx,ecx
        jz tail
block:
        store_uv
        subtract_uv
        fmul dword ptr [ebp+block_scale]
        fistp dword ptr [ebp+v_step]
        fxch st(4)
        fmul dword ptr [ebp+block_scale]
        fistp dword ptr [ebp+u_step]
        fadd dword ptr [ebp+v_block_step]
        fxch st(1)
        fadd dword ptr [ebp+z_block_step]
        fxch st(2)
        fadd dword ptr [ebp+u_block_step]
        fxch st(2)
        fxch st(1)
        fld1
        fdiv st,st(2)
        mov edx,dword ptr [ebp+v_step]
        mov eax,dword ptr [ebp+u_step]
        sar edx,16
        shl edx,row_bits
        sar eax,16
        add edx,eax
        mov dword ptr [ebp+integer_step],edx
        mov edx,dword ptr [ebp+v_step]
        mov ebx,dword ptr [ebp+u_step]
        and edx,0ffffh
        shr edx,1
        shl ebx,16
        or ebx,edx
        mov eax,dword ptr [ebp+v_fixed]
        mov edx,dword ptr [ebp+u_fixed]
        mov ecx,dword ptr [ebp+texture]
        sar eax,16
        sar edx,16
        shl eax,row_bits
        add eax,edx
if paletted
        and eax,0ffffh
        mov edx,eax
        mov esi,ecx
else
        mov esi,ecx
        add esi,eax
endif
        mov eax,dword ptr [ebp+v_fixed]
        and eax,0ffffh
        mov ecx,dword ptr [ebp+u_fixed]
        shr eax,1
        shl ecx,16
        or ecx,eax
if paletted
        mov eax,edx
        mov fraction_step,ebx
        fld dword ptr [ebp+light]
        fist dword ptr [ebp+palette_row]
        fadd dword ptr [ebp+light_step]
        fstp dword ptr [ebp+light]
        mov edx,_gPal16
        mov ebx,dword ptr [ebp+palette_row]
        shl ebx,9
        add ebx,edx
endif
        mov edx,dword ptr [ebp+integer_step]
if paletted
        push ebp
        mov ebp,eax
endif
        span_pixel 0,paletted
        span_pixel 1,paletted
        span_pixel 2,paletted
        span_pixel 3,paletted
        span_pixel 4,paletted
        span_pixel 5,paletted
        span_pixel 6,paletted
        span_pixel 7,paletted
        span_pixel 8,paletted
        span_pixel 9,paletted
        span_pixel 10,paletted
        span_pixel 11,paletted
        span_pixel 12,paletted
        span_pixel 13,paletted
        span_pixel 14,paletted
        span_pixel 15,paletted
if paletted
        add edi,32
        pop ebp
else
        add edi,16
endif
        project_next paletted
        dec dword ptr [ebp+block_count]
        jnz block
tail:
        mov dword ptr [ebp+integer_step],3f800000h
        mov ecx,dword ptr [ebp+texture]
        mov esi,ecx
        cmp dword ptr [ebp+tail_count],0
        jz done
        store_uv
        dec dword ptr [ebp+tail_count]
        jz tail_ready
        fstp dword ptr [ebp+palette_row]
        fstp dword ptr [ebp+palette_row]
        fld dword ptr [ebp+v_end]
        fld dword ptr [ebp+u_end]
        fld dword ptr [ebp+z_end]
        fdivr dword ptr [ebp+integer_step]
        fmul st(1),st
        fmulp st(2),st
if paletted
        fadd dword ptr [ebp+u_origin]
        fxch st(1)
        fadd dword ptr [ebp+v_origin]
        fxch st(1)
endif
        subtract_uv
        fidiv dword ptr [ebp+tail_count]
        fmul dword ptr [ebp+fixed_scale]
        fistp dword ptr [ebp+v_step]
        fxch st(4)
        fidiv dword ptr [ebp+tail_count]
        fmul dword ptr [ebp+fixed_scale]
        fistp dword ptr [ebp+u_step]
        fld st(1)
        fld st(2)
tail_ready:
if paletted
        fld dword ptr [ebp+light]
        fistp dword ptr [ebp+palette_row]
        mov edx,_gPal16
        mov eax,dword ptr [ebp+palette_row]
        shl eax,9
        add eax,edx
        mov dword ptr [ebp+palette_row],eax
endif
        mov ebx,dword ptr [ebp+u_fixed]
        mov ecx,dword ptr [ebp+v_fixed]
pixel:
        mov eax,ecx
if paletted
        mov edx,ebx
        sar eax,16
        sar edx,16
        shl eax,8
        add ebx,dword ptr [ebp+u_step]
        add edx,eax
        xor eax,eax
        and edx,0ffffh
        mov al,[esi+edx]
        add ecx,dword ptr [ebp+v_step]
        mov edx,dword ptr [ebp+palette_row]
        mov ax,[edx+eax*2]
        mov [edi],ax
        inc edi
        inc edi
else
        sar eax,16
        shl eax,9
        mov edx,ebx
        sar edx,16
        add eax,edx
        and eax,3ffffh
        mov al,[esi+eax]
        mov [edi],al
        inc edi
        add ebx,dword ptr [ebp+u_step]
        add ecx,dword ptr [ebp+v_step]
endif
        dec dword ptr [ebp+tail_count]
        jge pixel
done:
        ffree st(0)
        ffree st(1)
        ffree st(2)
        ffree st(3)
        ffree st(4)
        ffree st(5)
        ffree st(6)
        mov esp,ebp
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
if paletted
        ret 3ch
else
        ret 2ch
endif
endm

Poly_TexSpanA_256_ proc near
        perspective_span 1,8
Poly_TexSpanA_256_ endp

Poly_TexSpanA_512_ proc near
        perspective_span 0,9
Poly_TexSpanA_512_ endp

end
