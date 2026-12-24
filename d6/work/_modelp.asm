.386
.387
.model flat
extrn _gPal16:dword

.data
public _modelp_zbufptr, _modelp_zval, _modelp_deltaz, _modelp_width
public _modelp_height, _modelp_maxsrc
savedDestination dd 0
projectControl   dw 0
callerControl    dw 0
blockStepU       dd 0
blockStepV       dd 0
_modelp_zbufptr  dd 0
_modelp_zval     dd 0
_modelp_deltaz   dd 0
visibleDepth     dd 0
_modelp_width    dd 0
_modelp_height   dd 0
_modelp_maxsrc   dd 0

.code
public Model_TexSpanSub16_, Model_TexSpanSub16Trans_

planeU          equ dword ptr [ebp+18h]
planeV          equ dword ptr [ebp+1ch]
planeW          equ dword ptr [ebp+20h]
incU            equ dword ptr [ebp+24h]
incV            equ dword ptr [ebp+28h]
incW            equ dword ptr [ebp+2ch]
endU            equ dword ptr [ebp+30h]
endV            equ dword ptr [ebp+34h]
endW            equ dword ptr [ebp+38h]
tailCount       equ dword ptr [ebp+3ch]
blockCount      equ dword ptr [ebp+40h]
offsetU         equ dword ptr [ebp+44h]
offsetV         equ dword ptr [ebp+48h]
lightStep       equ dword ptr [ebp+4ch]
currentLight    equ dword ptr [ebp+50h]
texture         equ dword ptr [ebp-54h]
lightRow        equ dword ptr [ebp-50h]
one             equ dword ptr [ebp-40h]
stepScale       equ dword ptr [ebp-24h]
coordScale      equ dword ptr [ebp-20h]
fixedU          equ dword ptr [ebp-1ch]
fixedV          equ dword ptr [ebp-18h]
stepU           equ dword ptr [ebp-14h]
stepV           equ dword ptr [ebp-10h]

project_next macro
        fld st(0)
        fmul st,st(2)
        fadd offsetV
        fxch st(1)
        fmul st,st(4)
        fadd offsetU
endm

fixed_coordinates macro
        fld st(5)
        fmul coordScale
        fistp fixedU
        fld st(6)
        fmul coordScale
        fistp fixedV
endm

subtract_previous macro
        fsubr st(5),st
        fxch st(1)
        fsubr st(6),st
        fxch st(6)
endm

advance_depth macro
        mov eax,_modelp_deltaz
        add _modelp_zval,eax
        add _modelp_zbufptr,2
endm

sample_color macro sourceIndex, pixelOffset, transparent, tailPixel
        local done, in_range
        mov savedDestination,edi
        mov eax,_modelp_zval
        shr eax,16
        mov edi,_modelp_zbufptr
        cmp ax,[edi]
        mov edi,savedDestination
        jbe done
        mov visibleDepth,eax
        xor eax,eax
        cmp sourceIndex,0
        jg in_range
        mov sourceIndex,0
in_range:
        mov al,[esi+sourceIndex]
        if transparent
                or al,al
                jz done
        endif
        if tailPixel
                mov edx,lightRow
                mov ax,[edx+eax*2]
        else
                mov ax,[ebx+eax*2]
        endif
        mov [edi+pixelOffset],ax
        mov savedDestination,edi
        mov eax,visibleDepth
        mov edi,_modelp_zbufptr
        mov [edi],ax
        mov edi,savedDestination
done:
endm

block_pixel macro number, transparent
        sample_color ebp,number*2,transparent,0
        advance_depth
        add edx,blockStepV
        mov ebp,edx
        add ecx,blockStepU
        sar ebp,16
        mov eax,ecx
        imul ebp,_modelp_width
        sar eax,16
        add ebp,eax
        xor eax,eax
endm

render_block macro transparent
        mov ecx,texture
        mov esi,ecx
        fld currentLight
        fist lightRow
        fadd lightStep
        fstp currentLight
        mov eax,_gPal16
        mov ebx,lightRow
        shl ebx,9
        add ebx,eax
        mov ecx,stepU
        mov blockStepU,ecx
        mov ecx,stepV
        mov blockStepV,ecx
        mov ecx,fixedU
        mov edx,fixedV
        push ebp
        mov ebp,edx
        sar ebp,16
        imul ebp,_modelp_width
        mov eax,ecx
        sar eax,16
        add ebp,eax
        xor eax,eax
        block_pixel 0,transparent
        block_pixel 1,transparent
        block_pixel 2,transparent
        block_pixel 3,transparent
        block_pixel 4,transparent
        block_pixel 5,transparent
        block_pixel 6,transparent
        block_pixel 7,transparent
        block_pixel 8,transparent
        block_pixel 9,transparent
        block_pixel 10,transparent
        block_pixel 11,transparent
        block_pixel 12,transparent
        block_pixel 13,transparent
        block_pixel 14,transparent
        block_pixel 15,transparent
        add edi,32
        pop ebp
endm

model_span macro transparent
        local block_loop, partial_block, render_tail, tail_loop, finish
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        mov ebp,esp
        sub esp,54h
        mov texture,eax
        mov edi,edx
        fstcw callerControl
        mov ax,callerControl
        and eax,0fffffcffh
        mov projectControl,ax
        fldcw projectControl
        mov stepScale,45800000h
        mov coordScale,47800000h
        mov ecx,blockCount
        fld planeV
        fld planeU
        fld planeW
        fld1
        fdiv st,st(1)
        fld st(0)
        fmul st,st(4)
        fadd offsetV
        fxch st(1)
        fmul st,st(3)
        fadd offsetU
        fstp st(5)
        fstp st(5)
        fadd incW
        fxch st(1)
        fadd incU
        fxch st(2)
        fadd incV
        fld1
        fdiv st,st(2)
        project_next
        test ecx,ecx
        jz partial_block
block_loop:
        fixed_coordinates
        subtract_previous
        fmul stepScale
        fistp stepV
        fxch st(4)
        fmul stepScale
        fistp stepU
        fadd incV
        fxch st(1)
        fadd incW
        fxch st(2)
        fadd incU
        fxch st(2)
        fxch st(1)
        fld1
        fdiv st,st(2)
        render_block transparent
        project_next
        dec blockCount
        jnz block_loop
partial_block:
        mov one,3f800000h
        mov ecx,texture
        mov esi,ecx
        cmp tailCount,0
        jz finish
        fixed_coordinates
        dec tailCount
        jz render_tail
        fstp lightRow
        fstp lightRow
        fld endV
        fld endU
        fld endW
        fdivr one
        fmul st(1),st
        fmulp st(2),st
        fadd offsetU
        fxch st(1)
        fadd offsetV
        fxch st(1)
        subtract_previous
        fidiv tailCount
        fmul coordScale
        fistp stepV
        fxch st(4)
        fidiv tailCount
        fmul coordScale
        fistp stepU
        fld st(1)
        fld st(2)
render_tail:
        fld currentLight
        fistp lightRow
        mov edx,_gPal16
        mov eax,lightRow
        shl eax,9
        add eax,edx
        mov lightRow,eax
        mov ebx,fixedU
        mov ecx,fixedV
tail_loop:
        mov eax,ecx
        mov edx,ebx
        sar eax,16
        sar edx,16
        imul eax,_modelp_width
        add ebx,stepU
        add edx,eax
        sample_color edx,0,transparent,1
        add ecx,stepV
        advance_depth
        add edi,2
        dec tailCount
        jge tail_loop
finish:
        ffree st(0)
        ffree st(1)
        ffree st(2)
        ffree st(3)
        ffree st(4)
        ffree st(5)
        ffree st(6)
        fldcw callerControl
        mov esp,ebp
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
        ret 60
endm

Model_TexSpanSub16_ proc near
        model_span 0
Model_TexSpanSub16_ endp

Model_TexSpanSub16Trans_ proc near
        model_span 1
Model_TexSpanSub16Trans_ endp
end
