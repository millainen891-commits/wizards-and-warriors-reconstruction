.386
.387
.model flat
extrn _gPal16:dword
.data
fraction_step dd 0
integer_step dd 0
subspan_scale dd 45000000h
inverse_one dd 3f800000h
span_cw dw 0
saved_cw dw 0
u_step dd 0
v_step dd 0
.code
include perspect.inc
public Bsp_TexSpanAffine32_
packed_steps macro
        mov edx,[ebp-10h]
        mov eax,[ebp-14h]
        sar edx,16
        shl edx,8
        sar eax,16
        add edx,eax
        mov [ebp-40h],edx
        mov edx,[ebp-10h]
        mov ebx,[ebp-14h]
        and edx,0ffffh
        shr edx,1
        shl ebx,16
        or ebx,edx
        mov eax,[ebp-18h]
        mov edx,[ebp-1ch]
        mov ecx,[ebp-54h]
        sar eax,16
        sar edx,16
        shl eax,8
        add eax,edx
        and eax,0ffffh
        mov edx,eax
        mov esi,ecx
        mov eax,[ebp-18h]
        and eax,0ffffh
        mov ecx,[ebp-1ch]
        shr eax,1
        shl ecx,16
        or ecx,eax
        mov eax,edx
        mov fraction_step,ebx
        fld dword ptr [ebp+50h]
        fist dword ptr [ebp-50h]
        fadd dword ptr [ebp+4ch]
        fstp dword ptr [ebp+50h]
        mov edx,_gPal16
        mov ebx,[ebp-50h]
        shl ebx,9
        add ebx,edx
        mov edx,[ebp-40h]
endm

packed_pixel macro n,integer_delta,wrap_next
        local same_row
        mov al,[esi+ebp]
        add ecx,fraction_step
        adc ebp,integer_delta
        mov ax,[ebx+eax*2]
        mov [edi+n*2],ax
        test ch,80h
        je short same_row
        add ebp,100h
        and ch,7fh
same_row:
if wrap_next
        and ebp,0ffffh
        xor eax,eax
endif
endm

packed_row macro integer_delta,wrap_last
        packed_pixel 0,integer_delta,1
        packed_pixel 1,integer_delta,1
        packed_pixel 2,integer_delta,1
        packed_pixel 3,integer_delta,1
        packed_pixel 4,integer_delta,1
        packed_pixel 5,integer_delta,1
        packed_pixel 6,integer_delta,1
        packed_pixel 7,integer_delta,1
        packed_pixel 8,integer_delta,1
        packed_pixel 9,integer_delta,1
        packed_pixel 10,integer_delta,1
        packed_pixel 11,integer_delta,1
        packed_pixel 12,integer_delta,1
        packed_pixel 13,integer_delta,1
        packed_pixel 14,integer_delta,1
        packed_pixel 15,integer_delta,1
        packed_pixel 16,integer_delta,1
        packed_pixel 17,integer_delta,1
        packed_pixel 18,integer_delta,1
        packed_pixel 19,integer_delta,1
        packed_pixel 20,integer_delta,1
        packed_pixel 21,integer_delta,1
        packed_pixel 22,integer_delta,1
        packed_pixel 23,integer_delta,1
        packed_pixel 24,integer_delta,1
        packed_pixel 25,integer_delta,1
        packed_pixel 26,integer_delta,1
        packed_pixel 27,integer_delta,1
        packed_pixel 28,integer_delta,1
        packed_pixel 29,integer_delta,1
        packed_pixel 30,integer_delta,1
        packed_pixel 31,integer_delta,wrap_last
endm

span_entry macro
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        mov ebp,esp
        sub esp,54h
        mov [ebp-54h],eax
        mov edi,edx
        mov dword ptr [ebp-24h],45800000h
        mov dword ptr [ebp-20h],47800000h
        mov ecx,[ebp+40h]
endm

span_exit macro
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
        ret 3ch
endm

Bsp_TexSpanAffine32_ proc near
        span_entry
        fld dword ptr [ebp+18h]
        fld dword ptr [ebp+1ch]
        fld dword ptr [ebp+20h]
        fdivr inverse_one
        fmul st(1),st
        fmulp st(2),st
        fadd dword ptr [ebp+48h]
        fxch st(1)
        fadd dword ptr [ebp+44h]
        fld dword ptr [ebp+34h]
        fld dword ptr [ebp+30h]
        fld dword ptr [ebp+38h]
        fdivr inverse_one
        fmul st(1),st
        fmul st(2),st
        fstp dword ptr [ebp-32h]
        fadd dword ptr [ebp+44h]
        fxch st(1)
        fadd dword ptr [ebp+48h]
        fld st(3)
        fld st(3)
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-1ch]
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-18h]
        fsubr st(3),st
        fstp st(4)
        fsubr st(1),st
        fxch st(2)
        fld dword ptr [ebp+24h]
        fxch st(1)
        fdiv st,st(1)
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-10h]
        fxch st(1)
        fdiv st,st(1)
        fmul dword ptr [ebp-20h]
        fistp dword ptr [ebp-14h]
        packed_steps
        mov integer_step,edx
        mov edx,[ebp+40h]
        test edx,edx
        je affine_short
        push ebp
        mov ebp,eax
        xor eax,eax
affine_block:
        packed_row integer_step,1
        add edi,64
        dec edx
        jne affine_block
        mov eax,ebp
        pop ebp
affine_short:
        mov edx,[ebp+3ch]
        cmp edx,0
        je near ptr affine_done
        dec edx
        push ebp
        mov ebp,eax
        xor eax,eax
affine_tail:
        packed_pixel 0,integer_step,1
        inc edi
        inc edi
        dec edx
        jge affine_tail
        pop ebp
affine_done:
        span_exit
Bsp_TexSpanAffine32_ endp
public Bsp_TexSpanSub16_, Bsp_TexSpanSub16_Mip1_, Bsp_TexSpanSub16_Mip2_, Bsp_TexSpanSub16_Mip3_
Bsp_TexSpanSub16_ proc near
        perspective_span 7,07fh,07fh
Bsp_TexSpanSub16_ endp
Bsp_TexSpanSub16_Mip1_ proc near
        perspective_span 6,03fh,03fh
Bsp_TexSpanSub16_Mip1_ endp
Bsp_TexSpanSub16_Mip2_ proc near
        perspective_span 5,01fh,01fh
Bsp_TexSpanSub16_Mip2_ endp
Bsp_TexSpanSub16_Mip3_ proc near
        perspective_span 4,00fh,00fh
Bsp_TexSpanSub16_Mip3_ endp
bsp_projected32 label near
        span_entry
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
        je projected_short
projected_block:
        start_uv
        uv_difference
        fmul subspan_scale
        fistp dword ptr [ebp-10h]
        fxch st(4)
        fmul subspan_scale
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
        packed_steps
        push ebp
        mov ebp,eax
        xor eax,eax
        packed_row edx,0
        add edi,64
        pop ebp
        project_next
        dec dword ptr [ebp+40h]
        jne projected_block
projected_short:
        mov dword ptr [ebp-40h],3f800000h
        mov ecx,[ebp-54h]
        mov esi,ecx
        cmp dword ptr [ebp+3ch],0
        je projected_done
        start_uv
        dec dword ptr [ebp+3ch]
        je near ptr projected_palette
        fstp dword ptr [ebp-50h]
        fstp dword ptr [ebp-50h]
        fld dword ptr [ebp+34h]
        fld dword ptr [ebp+30h]
        fld dword ptr [ebp+38h]
        fdivr inverse_one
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
projected_palette:
        fld dword ptr [ebp+50h]
        fistp dword ptr [ebp-50h]
        mov edx,_gPal16
        mov eax,[ebp-50h]
        shl eax,9
        add eax,edx
        mov [ebp-50h],eax
        mov ebx,[ebp-1ch]
        mov ecx,[ebp-18h]
projected_tail:
        mov eax,ecx
        mov edx,ebx
        sar eax,16
        sar edx,16
        shl eax,8
        add ebx,[ebp-14h]
        add edx,eax
        xor eax,eax
        and edx,0ffffh
        mov al,[esi+edx]
        add ecx,[ebp-10h]
        mov edx,[ebp-50h]
        mov ax,[edx+eax*2]
        mov [edi],ax
        inc edi
        inc edi
        dec dword ptr [ebp+3ch]
        jge projected_tail
projected_done:
        span_exit

end
