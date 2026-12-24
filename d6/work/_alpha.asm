.386
.model flat
extrn _gTLSwitch:dword, _aDivTable32:byte, _aDivTable64:byte

.data
public _asm_xE, _asm_xStep, _asm_xNum, _asm_dXDst, _asm_width, _asm_invZ
_asm_xE          dd 0
_asm_xStep       dd 0
_asm_xNum        dd 0
_asm_dXDst       dd 0
_asm_width       dd 0
_asm_invZ        dw 0
pixelsLeft       dd 0
blendedColor     dd 0
depthCursor      dd 0

.code
public asm_ScaleAlphaLine_

scale_component macro componentShift, componentMask, table
        mov edx,eax
        if componentShift ne 0
                shr edx,componentShift
        endif
        and edx,componentMask
        add edx,ebx
        mov dl,table[edx]
        and edx,componentMask
        if componentShift ne 0
                shl edx,componentShift
        endif
endm

alpha_row macro redShift, greenMask
        local next_pixel, advance_pixel, check_width
next_pixel:
        mov ebx,depthCursor
        movzx eax,word ptr [ebx]
        cmp ax,_asm_invZ
        jg advance_pixel
        mov ax,[edi]
        movzx ebx,byte ptr [ebp]
        shl ebx,5
        cmp ebx,31*32
        je advance_pixel
        scale_component redShift,31,_aDivTable32
        mov blendedColor,edx
        if greenMask eq 63
                shl ebx,1
                scale_component 5,63,_aDivTable64
                add blendedColor,edx
                shr ebx,1
        else
                scale_component 5,31,_aDivTable32
                add blendedColor,edx
        endif
        scale_component 0,31,_aDivTable32
        add blendedColor,edx
        movzx eax,word ptr [esi]
        add eax,blendedColor
        mov [edi],ax
advance_pixel:
        inc edi
        inc edi
        inc depthCursor
        inc depthCursor
        add esi,_asm_xStep
        add esi,_asm_xStep
        add ebp,_asm_xStep
        add ecx,_asm_xNum
        cmp ecx,_asm_dXDst
        jle check_width
        inc esi
        inc esi
        inc ebp
        sub ecx,_asm_dXDst
check_width:
        dec pixelsLeft
        jnz next_pixel
endm

asm_ScaleAlphaLine_ proc near
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov edi,eax
        mov esi,ebx
        mov ebp,ecx
        mov depthCursor,edx
        mov ecx,_asm_xE
        mov eax,_asm_width
        mov pixelsLeft,eax
        mov ecx,_gTLSwitch
        or ecx,ecx
        jnz draw555
        alpha_row 11,63
        jmp finished
draw555:
        alpha_row 10,31
finished:
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
asm_ScaleAlphaLine_ endp
end
