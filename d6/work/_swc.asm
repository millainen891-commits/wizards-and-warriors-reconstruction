.386
.387
.model flat

extrn _psurf:dword, _curspan:dword, _spanx:dword, _spany:dword, _spancount:dword
extrn _r_rowbytes:dword, _g_spandest:dword, _destPtr:dword, _sourceptr:dword, _g_zbufdest:dword
extrn _r_xcenter:dword, _r_ycenter:dword, _f_x:dword, _f_y:dword, _f_width:dword
extrn _ga0:dword, _ga1:dword, _ga2:dword, _gb0:dword, _gb1:dword, _gb2:dword
extrn _gc0:dword, _gc1:dword, _gc2:dword
extrn _uz_0:dword, _vz_0:dword, _wz_0:dword, _uz_1:dword, _vz_1:dword, _wz_1:dword
extrn _remainder:dword, _subreps:dword, _uofs:dword, _vofs:dword
extrn _du_16:dword, _dv_16:dword, _dw_16:dword

.data
one             dd 1.0
block_width     dd 16.0
wide_block_width dd 32.0
block_scale     dd 4096.0
wide_block_scale dd 2048.0
fixed_scale     dd 65536.0
light_scale     dd 1048576.0
wide_light_scale dd 2097152.0
fixed_u         dd 0
fixed_v         dd 0
fixed_light     dd 0
step_u          dd 0
step_v          dd 0
step_light      dd 0
light_fraction  dd 0
depth_value     dd 0
row_offset      dd 0

.code
public swc_draw_32_x_32_sub_16_, swc_draw_64_x_64_sub_16_
public swc_draw_128_x_128_sub_16_, swc_draw_256_x_256_sub_16_, swc_draw_512_x_512_sub_16_

load_span macro
        mov _curspan,edx
        mov ebp,_curspan
        mov ebx,[ebp+4]
        mov _spanx,ebx
        mov ecx,[ebp+8]
        mov _spany,ecx
        mov eax,_r_rowbytes
        mov edx,_spany
        mov ebx,_spanx
        mul edx
        shl ebx,1
        mov ecx,_g_spandest
        mov edx,[ebp+12]
        add eax,ebx
        mov _spancount,edx
        mov row_offset,eax
        add ecx,eax
        mov _destPtr,ecx
        fild _spanx
        fild _spany
        fild _spancount
        fsub one
        fxch st(2)
        fstp _f_x
        fstp _f_y
        fstp _f_width
        mov ebx,_destPtr
        mov ecx,_sourceptr
        mov edi,ebx
        mov esi,ecx
endm

evaluate_plane macro stackpos,xslope,yslope
        fld st(stackpos)
        fmul yslope
        fld st(stackpos)
        fmul xslope
endm

span_endpoints macro
        fld _f_y
        fsub _r_ycenter
        fld _f_x
        fsub _r_xcenter
        evaluate_plane 1,_ga0,_ga1
        evaluate_plane 3,_gb0,_gb1
        evaluate_plane 5,_gc0,_gc1
        ffree st(6)
        ffree st(7)
        fxch st(5)
        fadd _ga2
        fxch st(3)
        fadd _gb2
        fxch st(1)
        fadd _gc2
        fxch st(3)
        fadd st,st(4)
        fxch st(1)
        fadd st,st(2)
        fld st(3)
        fadd st,st(6)
        ffree st(5)
        ffree st(6)
        fld _f_width
        fmul _ga0
        fld _f_width
        fmul _gb0
        fld _f_width
        fmul _gc0
        fxch st(2)
        fadd st,st(5)
        fxch st(1)
        fadd st,st(4)
        fxch st(2)
        fadd st,st(3)
        fstp _wz_1
        fstp _uz_1
        fstp _vz_1
        fstp _wz_0
        fstp _vz_0
        fstp _uz_0
endm

block_gradients macro
        local has_remainder,have_light
        mov edx,_spancount
        mov eax,edx
        shr edx,4
        and eax,15
        test eax,eax
        jnz has_remainder
        dec edx
        mov eax,16
has_remainder:
        mov _subreps,edx
        mov _remainder,eax
        mov ecx,_curspan
        test edx,edx
        jz have_light
        fld _f_width
        fdivr one
        fmul block_width
        fld _uz_1
        fsub _uz_0
        fld _vz_1
        fsub _vz_0
        fld _wz_1
        fsub _wz_0
        fxch st(2)
        fmul st,st(3)
        fxch st(1)
        fmul st,st(3)
        fxch st(2)
        fmul st,st(3)
        fld dword ptr [ecx+20]
        fmul light_scale
        fxch st(3)
        fstp _dv_16
        fstp _dw_16
        fstp _du_16
        fistp step_light
        ffree st(2)
have_light:
        fld dword ptr [ecx+16]
        fmul fixed_scale
        fistp fixed_light
        ffree st(1)
        ffree st(0)
        mov ecx,_subreps
endm

first_projection macro
        fld _vz_0
        fld _uz_0
        fld _wz_0
        fld1
        fdiv st,st(1)
        fld st(0)
        fmul st,st(4)
        fadd _vofs
        fxch st(1)
        fmul st,st(3)
        fadd _uofs
        fstp st(5)
        fstp st(5)
        fadd _dw_16
        fxch st(1)
        fadd _du_16
        fxch st(2)
        fadd _dv_16
        fld1
        fdiv st,st(2)
endm

project_next macro
        fld st(0)
        fmul st,st(2)
        fadd _vofs
        fxch st(1)
        fmul st,st(4)
        fadd _uofs
endm

save_coordinates macro
        fld st(5)
        fmul fixed_scale
        fistp fixed_u
        fld st(6)
        fmul fixed_scale
        fistp fixed_v
endm

coordinate_delta macro
        fsubr st(5),st
        fxch st(1)
        fsubr st(6),st
        fxch st(6)
endm

advance_projection macro
        save_coordinates
        coordinate_delta
        fmul block_scale
        fistp step_v
        fxch st(4)
        fmul block_scale
        fistp step_u
        fadd _dv_16
        fxch st(1)
        fadd _dw_16
        fxch st(2)
        fadd _du_16
        fxch st(2)
        fxch st(1)
        fld1
        fdiv st,st(2)
endm

cached_pixel macro pixel,texmask,rowshift
        add edx,step_v
        mov eax,[esi+ebp]
        add ecx,step_u
        mov ebp,edx
        sar ebp,16
        mov ebx,ecx
        sar ebx,16
        and ebp,texmask
if texmask eq 127 and pixel lt 5
        shl ebp,rowshift
        and ebx,texmask
else
        and ebx,texmask
        shl ebp,rowshift
endif
        mov [edi+pixel*2],ax
        shl ebx,1
        add ebp,ebx
if pixel ne 15 or texmask ne 31
        xor eax,eax
endif
endm

cached_block macro texmask,rowshift
if texmask eq 31
        mov edx,fixed_v
        xor eax,eax
else
        xor eax,eax
        mov edx,fixed_v
endif
        mov ecx,fixed_u
        mov ebp,edx
        sar ebp,16
        mov ebx,ecx
        sar ebx,16
        and ebp,texmask
        shl ebp,rowshift
        and ebx,texmask
        shl ebx,1
        add ebp,ebx
        irp pixel,<0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
        cached_pixel pixel,texmask,rowshift
        endm
        add edi,32
endm

last_block macro texmask,rowshift
        local have_steps,tail_loop
        save_coordinates
        dec _remainder
        jz have_steps
        fstp depth_value
        fstp depth_value
        fld _vz_1
        fld _uz_1
        fld _wz_1
        fdivr one
        fmul st(1),st
        fmulp st(2),st
        fadd _uofs
        fxch st(1)
        fadd _vofs
        fxch st(1)
        coordinate_delta
        fidiv _remainder
        fmul fixed_scale
        fistp step_v
        fxch st(4)
        fidiv _remainder
        fmul fixed_scale
        fistp step_u
        fld st(1)
        fld st(2)
have_steps:
        mov edx,fixed_v
        mov ecx,fixed_u
        mov ebp,edx
        mov ebx,ecx
        sar ebx,16
        sar ebp,16
        and ebx,texmask
        and ebp,texmask
        shl ebx,1
        shl ebp,rowshift
        xor eax,eax
        add ebp,ebx
tail_loop:
        mov eax,[esi+ebp]
        add edx,step_v
        add ecx,step_u
        mov ebp,edx
        mov ebx,ecx
        sar ebp,16
        sar ebx,16
        and ebp,texmask
        and ebx,texmask
        shl ebp,rowshift
        shl ebx,1
        mov [edi],ax
        add ebp,ebx
        add edi,2
        dec _remainder
        jge tail_loop
endm

write_depth macro depth_loop
        local next_z
        mov edx,_psurf
depth_loop:
        irp slot,<0,1,2,3,4,5,6>
        ffree st(slot)
        endm
        fld dword ptr [edx+52]
        fmul _f_y
        fld dword ptr [edx+48]
        fmul _f_x
        fld dword ptr [edx+44]
        faddp st(2),st
        mov eax,row_offset
        mov ebp,[edx+56]
        mov ebx,_g_zbufdest
        mov ecx,_spancount
        faddp st(1),st
        add ebx,eax
        fistp depth_value
        mov eax,depth_value
        mov edx,eax
next_z:
        shr eax,16
        dec ecx
        mov [ebx],ax
        add edx,ebp
        add ebx,2
        mov eax,edx
        test ecx,ecx
        jnz next_z
endm

draw_surface macro texmask,rowshift
        local next_span,block_loop,tail,depth
        push eax
        push edx
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        mov eax,_psurf
        mov edx,[eax+8]
next_span:
        load_span
        span_endpoints
        block_gradients
        first_projection
        project_next
        test ecx,ecx
        jz tail
block_loop:
        advance_projection
        cached_block texmask,rowshift
        project_next
        dec _subreps
        jnz block_loop
tail:
        cmp _remainder,0
        je depth
        last_block texmask,rowshift
        write_depth depth
        mov edx,_curspan
        mov ebx,[edx]
        mov edx,ebx
        test edx,edx
        jnz next_span
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
        pop edx
        pop eax
        ret
endm

swc_draw_32_x_32_sub_16_ proc near
        draw_surface 31,6
swc_draw_32_x_32_sub_16_ endp
swc_draw_64_x_64_sub_16_ proc near
        draw_surface 63,7
swc_draw_64_x_64_sub_16_ endp
swc_draw_128_x_128_sub_16_ proc near
        draw_surface 127,8
swc_draw_128_x_128_sub_16_ endp
swc_draw_256_x_256_sub_16_ proc near
        draw_surface 255,9
swc_draw_256_x_256_sub_16_ endp
swc_draw_512_x_512_sub_16_ proc near
        draw_surface 511,10
swc_draw_512_x_512_sub_16_ endp
end
