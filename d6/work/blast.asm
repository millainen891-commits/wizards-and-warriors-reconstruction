.386
.model flat
extrn _gTLSwitch:dword, _gDefaultPal16:dword

.data
public gClut
gClut           dw 4096 dup(0)
blendColor      dw 0

.code
public backDouble_, BlastLine_, BlastLineSlow_, memset16_, memsetpattern16_
public memset16TL50_, memset16TL25_, memset16TL12_
public memcpy8to16_, memcpy8to16Mouse_, memcpy8to16trans_, memcpy8to16pal_
public StretchLine_, StretchLineTrans_, CopyBlock_, asm_DrawChar_

begin_blit macro saveCount
        push ebp
        mov ebp,esp
if saveCount
        push ecx
endif
        push esi
        push edi
endm

end_blit macro saveCount,stackArgs
        pop edi
        pop esi
if saveCount
        pop ecx
endif
        mov esp,ebp
        pop ebp
if stackArgs
        ret stackArgs
else
        ret
endif
endm

backDouble_ proc near
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi,eax
        mov edi,edx
double_pixel:
        mov ax,[esi]
        mov [edi-2],ax
        mov [edi],ax
        sub esi,2
        sub edi,4
        dec ebx
        jnz double_pixel
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        pop eax
        ret
backDouble_ endp

next_span macro
        mov cl,[ebx]
        inc ebx
endm

advance_span macro
        add edi,ecx
        add esi,ecx
endm

clip_left macro part
        mov ecx,edi
        sub ecx,edx
        sub esi,ecx
        mov edi,edx
        mov edx,[ebp+8]
        jmp part
endm

BlastLine_ proc near
        begin_blit 0
        mov edi,eax
        mov esi,ebx
        mov ebx,edx
        mov edx,ecx
        xor ecx,ecx
find_span:
        next_span
        advance_span
        cmp edi,edx
        jge clipped_skip
        next_span
        advance_span
        cmp edi,edx
        jge clipped_run
        jmp find_span
clipped_skip:
        clip_left skip_run
clipped_run:
        clip_left draw_run
skip_next:
        next_span
skip_run:
        advance_span
        cmp edi,edx
        jge blast_done
        next_span
draw_run:
        mov eax,edi
        add eax,ecx
        cmp eax,edx
        jle copy_run
        mov ecx,edx
        sub ecx,edi
copy_run:
        mov eax,ecx
        shr ecx,2
        rep movsd
        mov ecx,eax
        and ecx,3
        rep movsb
        cmp edi,edx
        jl skip_next
blast_done:
        end_blit 0,4
BlastLine_ endp

BlastLineSlow_ proc near
        begin_blit 1
        mov esi,edx
        mov edi,eax
        mov ecx,ebx
slow_pixel:
        mov al,[esi]
        inc esi
        or al,al
        jz slow_skip
        mov [edi],al
slow_skip:
        inc edi
        dec ecx
        or ecx,ecx
        jnz slow_pixel
        end_blit 1,0
BlastLineSlow_ endp

fill_words macro paired
        local next_pixel
        begin_blit 0
        mov edi,eax
        mov eax,edx
next_pixel:
if paired
        mov [edi],eax
        inc edi
        inc edi
else
        mov [edi],ax
endif
        inc edi
        inc edi
        dec ebx
        or ebx,ebx
        jnz next_pixel
        end_blit 0,0
endm

memset16_ proc near
        fill_words 0
memset16_ endp
memsetpattern16_ proc near
        fill_words 1
memsetpattern16_ endp

blend_run macro mask,partial,weight
        local next_pixel
        mov edi,eax
if weight
        and edx,partial
        shr edx,weight
else
        and dx,mask
endif
        mov blendColor,dx
        xor ecx,ecx
        xor eax,eax
next_pixel:
        mov cx,[edi]
        mov ax,blendColor
        and cx,mask
        add eax,ecx
if weight eq 1
        mov cx,[edi]
        and ecx,partial
        shr ecx,1
        add eax,ecx
endif
        shr eax,1
        mov [edi],ax
        inc edi
        inc edi
        dec ebx
        or ebx,ebx
        jnz next_pixel
endm

blend_modes macro quarter
        local rgb555,done
        begin_blit 0
        push ecx
        mov ecx,_gTLSwitch
        or ecx,ecx
        jnz rgb555
        blend_run 0f79eh,0e71ch,quarter
done:
        pop ecx
        end_blit 0,0
rgb555:
        blend_run 07bdeh,0739ch,quarter
        jmp done
endm

memset16TL50_ proc near
        blend_modes 0
memset16TL50_ endp
memset16TL25_ proc near
        blend_modes 1
memset16TL25_ endp
memset16TL12_ proc near
        begin_blit 0
        push ecx
        blend_run 0f7deh,0c718h,2
        pop ecx
        end_blit 0,0
memset16TL12_ endp

indexed_line macro defaultPal,transparent
        local next_pixel,skip_pixel
        begin_blit defaultPal
        mov esi,edx
        mov edi,eax
if defaultPal
        mov ecx,ebx
        mov ebx,03e00h
        add ebx,_gDefaultPal16
endif
next_pixel:
        xor eax,eax
        mov al,[esi]
        inc esi
if transparent
        or al,al
        jz skip_pixel
endif
        mov ax,[ebx+eax*2]
        mov [edi],ax
skip_pixel:
        inc edi
        inc edi
        dec ecx
        or ecx,ecx
        jnz next_pixel
        end_blit defaultPal,0
endm

memcpy8to16_ proc near
        indexed_line 1,0
memcpy8to16_ endp
memcpy8to16Mouse_ proc near
        indexed_line 0,0
memcpy8to16Mouse_ endp
memcpy8to16trans_ proc near
        indexed_line 1,1
memcpy8to16trans_ endp
memcpy8to16pal_ proc near
        indexed_line 0,0
memcpy8to16pal_ endp

stretch_line macro transparent
        local next_pixel,skip_pixel,advance_src,test_error
        push ebp
        push esi
        push edi
        mov edi,eax
        mov esi,edx
if transparent
        xor eax,eax
endif
        shl ebx,1
        mov edx,ebx
        sub edx,ecx
        mov ebp,ecx
        shl ebp,1
        add ecx,edi
next_pixel:
        mov al,[esi]
if transparent
        or eax,eax
        jz skip_pixel
endif
        mov [edi],al
skip_pixel:
        jmp test_error
advance_src:
        inc esi
        sub edx,ebp
test_error:
        cmp edx,0
if transparent
        jg advance_src
else
        jge advance_src
endif
        inc edi
        add edx,ebx
        cmp edi,ecx
        jl next_pixel
        pop edi
        pop esi
        pop ebp
        ret
endm

StretchLine_ proc near
        stretch_line 0
StretchLine_ endp
StretchLineTrans_ proc near
        stretch_line 1
StretchLineTrans_ endp

CopyBlock_ proc near
        begin_blit 0
        mov edi,eax
        mov esi,edx
        mov edx,ecx
        cld
copy_row:
        mov ecx,ebx
        shr ecx,2
        rep movsd
        mov ecx,ebx
        and ecx,3
        rep movsb
        add edi,[ebp+8]
        add esi,[ebp+12]
        dec edx
        or edx,edx
        jnz copy_row
        end_blit 0,8
CopyBlock_ endp

asm_DrawChar_ proc near
        begin_blit 0
        mov esi,edx
        mov edi,eax
char_row:
        mov edx,ebx
char_pixel:
        mov al,[esi]
        inc esi
        or al,al
        jz char_skip
        mov [edi],al
char_skip:
        inc edi
        dec edx
        or edx,edx
        jnz char_pixel
        add edi,[ebp+8]
        dec ecx
        or ecx,ecx
        jnz char_row
        end_blit 0,4
asm_DrawChar_ endp
end
