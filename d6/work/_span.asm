.386
.model flat
extrn _psurf:dword, _curspan:dword, _spanx:dword, _spany:dword, _spancount:dword
extrn _r_rowbytes:dword, _g_spandest:dword, _g_zbufdest:dword, _jhpdestptr:dword
extrn _sourceptr:dword, _f_x:dword, _f_y:dword, _f_width:dword
extrn _r_xcenter:dword, _r_ycenter:dword, _ga0:dword, _ga1:dword, _ga2:dword
extrn _gb0:dword, _gb1:dword, _gb2:dword, _gc0:dword, _gc1:dword, _gc2:dword
extrn _uz_0:dword, _vz_0:dword, _wz_0:dword, _uz_1:dword, _vz_1:dword, _wz_1:dword
extrn _subreps:dword, _remainder:dword, _du_16:dword, _dv_16:dword, _dw_16:dword
extrn _vofs:dword, _uofs:dword, _gPal16:dword

.data
one              dd 1.0
subspanWidth     dd 16.0
doubleWidth      dd 32.0
fixedPerSubspan  dd 4096.0
fixedPerDouble   dd 2048.0
fixedPoint       dd 65536.0
subspanFixed     dd 1048576.0
doubleFixed      dd 2097152.0
uFixed           dd 0
vFixed           dd 0
lightFixed       dd 0
duFixed          dd 0
dvFixed          dd 0
dLightFixed      dd 0
lightPalette     dd 0
scratch          dd 0
rowOffset        dd 0
skipFirst        dd 0
stippleZ         dd 0
stippleZStep     dd 0
stippleZPtr      dd 0

.code

span_planes macro
        fld     _f_y
        fsub    _r_ycenter
        fld     _f_x
        fsub    _r_xcenter
        fld     st(1)
        fmul    _ga1
        fld     st(1)
        fmul    _ga0
        fld     st(3)
        fmul    _gb1
        fld     st(3)
        fmul    _gb0
        fld     st(5)
        fmul    _gc1
        fld     st(5)
        fmul    _gc0
        ffree   st(6)
        ffree   st(7)
        fxch    st(5)
        fadd    _ga2
        fxch    st(3)
        fadd    _gb2
        fxch    st(1)
        fadd    _gc2
        fxch    st(3)
        fadd    st,st(4)
        fxch    st(1)
        fadd    st,st(2)
        fld     st(3)
        fadd    st,st(6)
        ffree   st(5)
        ffree   st(6)
        fld     _f_width
        fmul    _ga0
        fld     _f_width
        fmul    _gb0
        fld     _f_width
        fmul    _gc0
        fxch    st(2)
        fadd    st,st(5)
        fxch    st(1)
        fadd    st,st(4)
        fxch    st(2)
        fadd    st,st(3)
        fstp    _wz_1
        fstp    _uz_1
        fstp    _vz_1
        fstp    _wz_0
        fstp    _vz_0
        fstp    _uz_0
endm

depth_origin macro
        fld     dword ptr [edx+34h]
        fmul    _f_y
        fld     dword ptr [edx+30h]
        fmul    _f_x
        fld     dword ptr [edx+2ch]
        faddp   st(2),st
        mov     eax,rowOffset
        mov     ebp,[edx+38h]
        mov     ebx,_g_zbufdest
        mov     ecx,_spancount
        faddp   st(1),st
        add     ebx,eax
endm

next_endpoint macro
        fld     st(0)
        fmul    st,st(2)
        fadd    _vofs
        fxch    st(1)
        fmul    st,st(4)
        fadd    _uofs
endm

save_texcoords macro
        fld     st(5)
        fmul    fixedPoint
        fistp   uFixed
        fld     st(6)
        fmul    fixedPoint
        fistp   vFixed
endm

diff_texcoords macro
        fsubr   st(5),st
        fxch    st(1)
        fsubr   st(6),st
        fxch    st(6)
endm

double_stride macro
        mov     eax,duFixed
        mov     edx,dvFixed
        shl     eax,1
        shl     edx,1
        mov     duFixed,eax
        mov     dvFixed,edx
endm

texture_address macro texBits
        mov     ebp,edx
        sar     ebp,16
        mov     ebx,ecx
        sar     ebx,16
        and     ebp,(1 shl texBits)-1
        shl     ebp,texBits
        and     ebx,(1 shl texBits)-1
        add     ebp,ebx
endm

shade_pixel macro displacement,texBits,writeDepth
        mov     ebx,lightPalette
        mov     al,[esi+ebp]
        add     edx,dvFixed
        add     ecx,duFixed
        mov     ebp,edx
        mov     eax,[ebx+eax*2]
        sar     ebp,16
        mov     ebx,ecx
        sar     ebx,16
        and     ebp,(1 shl texBits)-1
        shl     ebp,texBits
        and     ebx,(1 shl texBits)-1
        if writeDepth
        mov     [edi+displacement],ax
        add     ebp,ebx
        else
        add     ebp,ebx
        mov     [edi+displacement],ax
        endif
endm

stipple_pixel macro displacement,texBits
        local   hidden
        shr     eax,16
        cmp     ax,[ebx+displacement]
        jbe     hidden
        mov     [ebx+displacement],ax
        xor     eax,eax
        mov     ebx,lightPalette
        mov     al,[esi+ebp]
        mov     eax,[ebx+eax*2]
        mov     [edi+displacement],ax
hidden:
        add     edx,dvFixed
        add     ecx,duFixed
        mov     ebp,edx
        mov     ebx,ecx
        sar     ebp,16
        sar     ebx,16
        and     ebp,(1 shl texBits)-1
        and     ebx,(1 shl texBits)-1
        shl     ebp,texBits
        add     ebp,ebx
endm

advance_stipple macro byteCount
        mov     eax,stippleZ
        mov     ebx,stippleZPtr
        add     ebx,byteCount
        add     eax,stippleZStep
        mov     stippleZPtr,ebx
        mov     stippleZ,eax
endm

adjust_start macro
        mov     skipFirst,1
        mov     ebx,_spanx
        add     ebx,1
        mov     _spanx,ebx
endm

draw_surface macro procName,texBits,writeDepth,stipple
        local   nextSpan,advanceSpan,evenRow,startReady,remainderReady,noGroups,groupsDone
        local   drawGroup,drawTail,tailPixel,endTexture,depthLoop
        public procName
procName proc near
        push    eax
        push    edx
        push    ebx
        push    ecx
        push    esi
        push    edi
        push    ebp
        mov     eax,_psurf
        mov     edx,[eax+8]
nextSpan:
        mov     _curspan,edx
        mov     ebp,_curspan
        mov     ebx,[ebp+4]
        mov     _spanx,ebx
        mov     ecx,[ebp+8]
        mov     _spany,ecx
        mov     eax,_r_rowbytes
        if stipple
        mov     skipFirst,0
        and     ecx,1
        test    ecx,ecx
        jz      evenRow
        and     ebx,1
        test    ebx,ebx
        jz      startReady
        adjust_start
        jmp     startReady
evenRow:
        and     ebx,1
        test    ebx,ebx
        jnz     startReady
        adjust_start
startReady:
        endif
        mov     edx,_spany
        mov     ebx,_spanx
        mul     edx
        shl     ebx,1
        mov     ecx,_g_spandest
        mov     edx,[ebp+0ch]
        add     eax,ebx
        if stipple
        sub     edx,skipFirst
        test    edx,edx
        jz      advanceSpan
        endif
        mov     _spancount,edx
        mov     rowOffset,eax
        add     ecx,eax
        mov     _jhpdestptr,ecx
        fild    _spanx
        fild    _spany
        fild    _spancount
        fsub    one
        fxch    st(2)
        fstp    _f_x
        fstp    _f_y
        fstp    _f_width
        mov     ebx,_jhpdestptr
        mov     ecx,_sourceptr
        mov     edi,ebx
        mov     esi,ecx
        if stipple
        mov     edx,_psurf
        depth_origin
        shl     ebp,1
        mov     stippleZStep,ebp
        mov     stippleZPtr,ebx
        fistp   stippleZ
        ffree   st(0)
        ffree   st(1)
        ffree   st(2)
        ffree   st(3)
        endif
        span_planes
        mov     edx,_spancount
        mov     eax,edx
        shr     edx,4
        and     eax,15
        test    eax,eax
        jnz     remainderReady
        dec     edx
        mov     eax,16
remainderReady:
        mov     _subreps,edx
        mov     _remainder,eax
        mov     ecx,_curspan
        test    edx,edx
        jz      noGroups
        fld     _f_width
        fdivr   one
        fmul    subspanWidth
        fld     _uz_1
        fsub    _uz_0
        fld     _vz_1
        fsub    _vz_0
        fld     _wz_1
        fsub    _wz_0
        fxch    st(2)
        fmul    st,st(3)
        fxch    st(1)
        fmul    st,st(3)
        fxch    st(2)
        fmul    st,st(3)
        fld     dword ptr [ecx+14h]
        fmul    subspanFixed
        fxch    st(3)
        fstp    _dv_16
        fstp    _dw_16
        fstp    _du_16
        fistp   dLightFixed
        ffree   st(2)
noGroups:
        fld     dword ptr [ecx+10h]
        fmul    fixedPoint
        fistp   lightFixed
        ffree   st(1)
        ffree   st(0)
        mov     ecx,_subreps
        fld     _vz_0
        fld     _uz_0
        fld     _wz_0
        fld1
        fdiv    st,st(1)
        fld     st(0)
        fmul    st,st(4)
        fadd    _vofs
        fxch    st(1)
        fmul    st,st(3)
        fadd    _uofs
        fstp    st(5)
        fstp    st(5)
        fadd    _dw_16
        fxch    st(1)
        fadd    _du_16
        fxch    st(2)
        fadd    _dv_16
        fld1
        fdiv    st,st(2)
        next_endpoint
        test    ecx,ecx
        jz      groupsDone
drawGroup:
        save_texcoords
        diff_texcoords
        fmul    fixedPerSubspan
        fistp   dvFixed
        fxch    st(4)
        fmul    fixedPerSubspan
        fistp   duFixed
        if stipple
        double_stride
        endif
        fadd    _dv_16
        fxch    st(1)
        fadd    _dw_16
        fxch    st(2)
        fadd    _du_16
        fxch    st(2)
        fxch    st(1)
        fld1
        fdiv    st,st(2)
        mov     eax,lightFixed
        mov     edx,dLightFixed
        mov     ecx,_gPal16
        mov     ebx,eax
        shr     eax,16
        add     ebx,edx
        shl     eax,9
        mov     lightFixed,ebx
        add     eax,ecx
        mov     edx,vFixed
        mov     ecx,uFixed
        texture_address texBits
        mov     lightPalette,eax
        if stipple
        mov     ebx,stippleZPtr
        mov     eax,stippleZ
        stipple_pixel 0,texBits
        irp ofs,<4,8,12,16,20,24,28>
        mov     eax,stippleZ
        mov     ebx,stippleZPtr
        add     eax,stippleZStep
        mov     stippleZ,eax
        stipple_pixel ofs,texBits
        endm
        advance_stipple 32
        else
        irp ofs,<0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30>
        xor     eax,eax
        xor     ebx,ebx
        shade_pixel ofs,texBits,writeDepth
        endm
        endif
        add     edi,32
        next_endpoint
        dec     _subreps
        jnz     drawGroup
groupsDone:
        cmp     _remainder,0
        jz      endTexture
        save_texcoords
        dec     _remainder
        jz      drawTail
        fstp    scratch
        fstp    scratch
        fld     _vz_1
        fld     _uz_1
        fld     _wz_1
        fdivr   one
        fmul    st(1),st
        fmulp   st(2),st
        fadd    _uofs
        fxch    st(1)
        fadd    _vofs
        fxch    st(1)
        diff_texcoords
        fidiv   _remainder
        fmul    fixedPoint
        fistp   dvFixed
        fxch    st(4)
        fidiv   _remainder
        fmul    fixedPoint
        fistp   duFixed
        if stipple
        double_stride
        endif
        fld     st(1)
        fld     st(2)
drawTail:
        mov     eax,lightFixed
        mov     edx,vFixed
        shr     eax,16
        mov     ebx,_gPal16
        shl     eax,9
        mov     ecx,uFixed
        add     eax,ebx
        texture_address texBits
        mov     lightPalette,eax
        if stipple
        mov     ebx,stippleZPtr
        mov     eax,stippleZ
tailPixel:
        stipple_pixel 0,texBits
        add     edi,4
        advance_stipple 4
        dec     _remainder
        else
        xor     eax,eax
        xor     ebx,ebx
tailPixel:
        shade_pixel 0,texBits,writeDepth
        add     edi,2
        xor     eax,eax
        endif
        dec     _remainder
        jge     tailPixel
        if writeDepth
        mov     edx,_psurf
        endif
endTexture:
        irp slot,<0,1,2,3,4,5,6>
        ffree   st(slot)
        endm
        if writeDepth and (stipple eq 0)
        depth_origin
        fistp   scratch
        mov     eax,scratch
        mov     edx,eax
depthLoop:
        shr     eax,16
        dec     ecx
        mov     [ebx],ax
        add     edx,ebp
        add     ebx,2
        mov     eax,edx
        test    ecx,ecx
        jnz     depthLoop
        endif
advanceSpan:
        mov     edx,_curspan
        mov     ebx,[edx]
        mov     edx,ebx
        test    edx,edx
        jnz     nextSpan
        pop     ebp
        pop     edi
        pop     esi
        pop     ecx
        pop     ebx
        pop     edx
        pop     eax
        ret
procName endp
endm

draw_surface surf_draw_128_x_128_sub_16_,7,1,0
draw_surface surf_draw_128_x_128_sub_16_nz_,7,0,0
draw_surface surf_draw_64_x_64_sub_16_,6,1,0
draw_surface surf_draw_64_x_64_sub_16_nz_,6,0,0
draw_surface surf_draw_32_x_32_sub_16_,5,1,0
draw_surface surf_draw_32_x_32_sub_16_nz_,5,0,0
draw_surface surf_draw_16_x_16_sub_16_,4,1,0
draw_surface surf_draw_16_x_16_sub_16_nz_,4,0,0
draw_surface stipple_draw_128_x_128_sub_16_,7,1,1
end
