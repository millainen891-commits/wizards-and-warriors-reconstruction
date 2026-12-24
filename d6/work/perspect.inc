span_pixel macro col, u_bits, u_mask, v_mask
        mov al,[esi+ebp]
        add edx,v_step
        mov ebp,edx
        add ecx,u_step
        sar ebp,16
        mov ax,[ebx+eax*2]
        and ebp,v_mask
        mov [edi+col*2],ax
        mov eax,ecx
        shl ebp,u_bits
        sar eax,16
        and eax,u_mask
        add ebp,eax
        xor eax,eax
endm

start_uv macro
        fld st(5)
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-1ch]
        fld st(6)
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-18h]
endm

project_next macro
        fld st(0)
        fmul st,st(2)
        fadd dword ptr [ebp+48h]
        fxch st(1)
        fmul st,st(4)
        fadd dword ptr [ebp+44h]
endm

uv_difference macro
        fsubr st(5),st
        fxch st(1)
        fsubr st(6),st
        fxch st(6)
endm

perspective_span macro u_bits,u_mask,v_mask
        local full_span,short_span,last_palette,last_pixel,done
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        mov ebp,esp
        sub esp,54h
        mov [ebp-54h],eax
        mov edi,edx
        fstcw saved_cw
        mov ax,saved_cw
        and eax,0fffffcffh
        mov span_cw,ax
        fldcw span_cw
        mov dword ptr [ebp-24h],45800000h
        mov dword ptr [ebp-20h],47800000h
        mov ecx,[ebp+40h]
        fld dword ptr [ebp+1ch]
        fld dword ptr [ebp+18h]
        fld dword ptr [ebp+20h]
        fld1
        fdiv st,st(1)
        fld st(0)
        fmul st,st(4)
        fadd dword ptr [ebp+48h]
        fxch st(1)
        fmul st,st(3)
        fadd dword ptr [ebp+44h]
        fstp st(5)
        fstp st(5)
        fadd dword ptr [ebp+2ch]
        fxch st(1)
        fadd dword ptr [ebp+24h]
        fxch st(2)
        fadd dword ptr [ebp+28h]
        fld1
        fdiv st,st(2)
        project_next
        test ecx,ecx
        je short_span
full_span:
        start_uv
        uv_difference
        fmul dword ptr [ebp-24h]
        fistp dword ptr [ebp-10h]
        fxch st(4)
        fmul dword ptr [ebp-24h]
        fistp dword ptr [ebp-14h]
        fadd dword ptr [ebp+28h]
        fxch st(1)
        fadd dword ptr [ebp+2ch]
        fxch st(2)
        fadd dword ptr [ebp+24h]
        fxch st(2)
        fxch st(1)
        fld1
        fdiv st,st(2)
        mov ecx,[ebp-54h]
        mov esi,ecx
        fld dword ptr [ebp+50h]
        fist dword ptr [ebp-50h]
        fadd dword ptr [ebp+4ch]
        fstp dword ptr [ebp+50h]
        mov eax,_gPal16
        mov ebx,[ebp-50h]
        shl ebx,9
        add ebx,eax
        mov ecx,[ebp-14h]
        mov u_step,ecx
        mov ecx,[ebp-10h]
        mov v_step,ecx
        mov ecx,[ebp-1ch]
        mov edx,[ebp-18h]
        push ebp
        mov ebp,edx
        sar ebp,16
        and ebp,v_mask
        shl ebp,u_bits
        mov eax,ecx
        sar eax,16
        and eax,u_mask
        add ebp,eax
        xor eax,eax
        span_pixel 0,u_bits,u_mask,v_mask
        span_pixel 1,u_bits,u_mask,v_mask
        span_pixel 2,u_bits,u_mask,v_mask
        span_pixel 3,u_bits,u_mask,v_mask
        span_pixel 4,u_bits,u_mask,v_mask
        span_pixel 5,u_bits,u_mask,v_mask
        span_pixel 6,u_bits,u_mask,v_mask
        span_pixel 7,u_bits,u_mask,v_mask
        span_pixel 8,u_bits,u_mask,v_mask
        span_pixel 9,u_bits,u_mask,v_mask
        span_pixel 10,u_bits,u_mask,v_mask
        span_pixel 11,u_bits,u_mask,v_mask
        span_pixel 12,u_bits,u_mask,v_mask
        span_pixel 13,u_bits,u_mask,v_mask
        span_pixel 14,u_bits,u_mask,v_mask
        span_pixel 15,u_bits,u_mask,v_mask
        add edi,32
        pop ebp
        project_next
        dec dword ptr [ebp+40h]
        jne full_span
short_span:
        mov dword ptr [ebp-40h],3f800000h
        mov ecx,[ebp-54h]
        mov esi,ecx
        cmp dword ptr [ebp+3ch],0
        je done
        start_uv
        dec dword ptr [ebp+3ch]
        je last_palette
        fstp dword ptr [ebp-50h]
        fstp dword ptr [ebp-50h]
        fld dword ptr [ebp+34h]
        fld dword ptr [ebp+30h]
        fld dword ptr [ebp+38h]
        fdivr dword ptr [ebp-40h]
        fmul st(1),st
        fmulp st(2),st
        fadd dword ptr [ebp+44h]
        fxch st(1)
        fadd dword ptr [ebp+48h]
        fxch st(1)
        uv_difference
        fidiv dword ptr [ebp+3ch]
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-10h]
        fxch st(4)
        fidiv dword ptr [ebp+3ch]
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-14h]
        fld st(1)
        fld st(2)
last_palette:
        fld dword ptr [ebp+50h]
        fistp dword ptr [ebp-50h]
        mov edx,_gPal16
        mov eax,[ebp-50h]
        shl eax,9
        add eax,edx
        mov [ebp-50h],eax
        mov ebx,[ebp-1ch]
        mov ecx,[ebp-18h]
last_pixel:
        mov eax,ecx
        mov edx,ebx
        sar eax,16
        and eax,v_mask
        sar edx,16
        and edx,u_mask
        shl eax,u_bits
        add ebx,[ebp-14h]
        add edx,eax
        xor eax,eax
        mov al,[esi+edx]
        add ecx,[ebp-10h]
        mov edx,[ebp-50h]
        mov ax,[edx+eax*2]
        mov [edi],ax
        inc edi
        inc edi
        dec dword ptr [ebp+3ch]
        jge last_pixel
done:
        ffree st(0)
        ffree st(1)
        ffree st(2)
        ffree st(3)
        ffree st(4)
        ffree st(5)
        ffree st(6)
        fldcw saved_cw
        mov esp,ebp
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
        ret 3ch
endm
