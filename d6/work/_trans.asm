.386
.model flat
extrn _gPal16:dword
.data
public _t_yScale, _t_yPos, _t_offsets, _t_surface, _t_x, _t_twidth
public _t_srcScale, _t_dstScale, _t_clipR, _t_clipL, _t_dest, _t_zbuf
public _t_rowBytes, _t_height, _t_light, _t_zbufVal
_t_yScale   dd 0
_t_yPos     dd 0
_t_offsets  dd 0
_t_surface  dd 0
_t_x        dd 0
_t_twidth   dd 0
_t_srcScale dd 0
_t_dstScale dd 0
_t_clipR    dd 0
_t_clipL    dd 0
_t_dest     dd 0
_t_zbuf     dd 0
_t_rowBytes dd 0
_t_height   dd 0
_t_light    dd 0
_t_zbufVal  dd 0
run_state   dd 7 dup (0)
column_offset equ run_state[4]
clip_left_fixed equ run_state[8]
source_left equ run_state[12]
next_column equ run_state[16]
run_length equ run_state[20]

.code
public trans8to16_, asm_ScaleAlphaTrans_, asm_ScaleAlphaTransZBuf_

trans8to16_ proc near
        push ebp
        mov ebp,esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi,eax
        mov esi,edx
        mov edx,ebx
        mov [ebp-4],ecx
        mov ebx,31*512
        add ebx,_gPal16
        xor ecx,ecx
find_left:
        mov cl,[esi]
        inc esi
        add edi,ecx
        add edi,ecx
        cmp edi,edx
        jge clipped_skip
        mov cl,[esi]
        inc esi
        add edi,ecx
        add edi,ecx
        add esi,ecx
        cmp edi,edx
        jge clipped_copy
        jmp find_left
clipped_skip:
        mov ecx,edi
        sub ecx,edx
        shr ecx,1
        mov edi,edx
        mov edx,[ebp-4]
        jmp skip_span
clipped_copy:
        mov ecx,edi
        sub ecx,edx
        shr ecx,1
        sub esi,ecx
        mov edi,edx
        mov edx,[ebp-4]
        jmp copy_span
next_unscaled_span:
        mov cl,[esi]
        inc esi
skip_span:
        add edi,ecx
        add edi,ecx
        cmp edi,edx
        jge unscaled_done
        mov cl,[esi]
        inc esi
copy_span:
        mov eax,edi
        add eax,ecx
        add eax,ecx
        cmp eax,edx
        jle size_ready
        mov ecx,edx
        sub ecx,edi
        shr ecx,1
size_ready:
        or ecx,ecx
        je after_copy
copy_pixel:
        xor eax,eax
        mov al,[esi]
        mov ax,[ebx+eax*2]
        mov [edi],ax
        inc esi
        inc edi
        inc edi
        dec ecx
        jne copy_pixel
after_copy:
        cmp edi,edx
        jl next_unscaled_span
unscaled_done:
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        pop eax
        mov esp,ebp
        pop ebp
        ret
trans8to16_ endp

sample_pixel macro
        mov edx,ecx
        shr edx,16
        movzx edx,byte ptr [esi+edx]
        mov dx,[ebp+edx*2]
        mov [edi],dx
endm

scaled_draw macro z_test
        local row_loop, span_loop, left_done, width_ready, next_span, row_done
        local color_loop, depth_loop, keep_depth
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov ebp,_t_light
        shl ebp,9
        add ebp,_gPal16
        mov eax,_t_clipL
        inc eax
        shl eax,16
        dec eax
        mov clip_left_fixed,eax
row_loop:
        mov esi,_t_yPos
        shr esi,16
        shl esi,2
        add esi,_t_offsets
        mov esi,[esi]
        add esi,_t_surface
        mov edx,_t_x
        shl edx,16
        mov eax,_t_twidth
        mov source_left,eax
span_loop:
        movzx eax,byte ptr [esi]
        inc esi
        mov edi,eax
        imul edi,_t_dstScale
        add edx,edi
        sub source_left,eax
        je row_done
        movzx eax,byte ptr [esi]
        inc esi
        mov ebx,edx
        sar ebx,16
        imul eax,_t_dstScale
        add edx,eax
        shr eax,16
        xor ecx,ecx
        cmp ebx,_t_clipL
        jge left_done
        cmp edx,clip_left_fixed
        jle next_span
        sub eax,_t_clipL
        add eax,ebx
        mov edi,_t_srcScale
        neg ebx
        add ebx,_t_clipL
        imul edi,ebx
        add ecx,edi
        mov ebx,_t_clipL
left_done:
        cmp ebx,_t_clipR
        jg next_span
        mov edi,_t_clipR
        sub edi,eax
        cmp ebx,edi
        jle width_ready
        mov eax,_t_clipR
        sub eax,ebx
width_ready:
        mov edi,_t_dest
        shl ebx,1
        add edi,ebx
        mov next_column,edx
        mov run_length,eax
        or eax,eax
        je next_span
if z_test
        mov column_offset,ebx
        mov ebx,_t_zbuf
        add ebx,column_offset
color_loop:
        mov run_length,eax
        mov eax,_t_zbufVal
        cmp ax,[ebx]
        jbe keep_depth
        sample_pixel
        mov [ebx],ax
keep_depth:
        add ebx,2
        inc edi
        inc edi
        add ecx,_t_srcScale
        mov eax,run_length
        dec eax
        jne color_loop
        mov edx,next_column
        mov ebx,column_offset
else
color_loop:
        sample_pixel
        inc edi
        inc edi
        add ecx,_t_srcScale
        dec eax
        jne color_loop
        sample_pixel
        mov eax,run_length
        mov edx,_t_zbufVal
        mov edi,_t_zbuf
        add edi,ebx
depth_loop:
        mov [edi],dx
        inc edi
        inc edi
        dec eax
        jne depth_loop
        mov [edi],dx
        mov edx,next_column
endif
next_span:
        dec esi
        movzx eax,byte ptr [esi]
        inc esi
        add esi,eax
        sub source_left,eax
        jne span_loop
row_done:
        mov eax,_t_rowBytes
        add _t_dest,eax
        add _t_zbuf,eax
        mov eax,_t_yScale
        add _t_yPos,eax
        dec _t_height
        jne row_loop
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
endm

asm_ScaleAlphaTrans_ proc near
        scaled_draw 0
asm_ScaleAlphaTrans_ endp

asm_ScaleAlphaTransZBuf_ proc near
        scaled_draw 1
asm_ScaleAlphaTransZBuf_ endp
end
