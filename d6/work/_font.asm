.386
.model flat
extrn _gFGColor:byte, _gBGColor:byte, _gSGColor:byte, _gFontMode:byte
extrn _gFontPal16:dword

.data
foreground16    dw 1
background16    dw 1
shadow16        dw 1

.code
public asm_DrawChar1Plane_, asm_DrawCharColor_, asm_DrawChar1Plane16_, asm_DrawCharColor16_

cache_color macro source,destination
        xor eax,eax
        mov al,source
        shl eax,1
        add eax,03e00h
        add eax,_gFontPal16
        mov ax,[eax]
        mov destination,ax
endm

glyph_rows macro depth,onePlane,mode,finished
        local next_row,next_pixel,background,shadow,advance
if depth eq 8 or onePlane eq 0
if mode eq 0
if depth eq 8
        mov ah,_gFGColor
endif
elseif mode eq 2
if onePlane
        mov ah,_gFGColor
else
        mov ah,_gSGColor
endif
else
        mov ah,_gBGColor
endif
endif
next_row:
        mov edx,ebx
next_pixel:
if depth eq 16 and onePlane eq 0 and mode eq 0
        xor eax,eax
endif
        mov al,[esi]
        inc esi
        or al,al
if mode eq 1 or mode eq 3
        jz background
else
        jz advance
endif
        cmp al,0ffh
if mode ge 2
        je shadow
else
        je advance
endif
if depth eq 16 and onePlane
        mov ax,foreground16
        mov [edi],ax
elseif depth eq 16 and mode eq 0
        mov ax,[ebp+eax*2]
        mov [edi],ax
elseif onePlane and (mode eq 0 or mode eq 2)
        mov [edi],ah
else
if onePlane
        mov al,_gFGColor
endif
        mov [edi],al
endif
if mode ne 0
        jmp advance
endif
if mode ge 2
shadow:
if depth eq 16 and onePlane
        mov ax,shadow16
        mov [edi],ax
elseif mode eq 2 and onePlane eq 0
        mov [edi],ah
else
        mov al,_gSGColor
        mov [edi],al
endif
if mode eq 3
        jmp advance
endif
endif
if mode eq 1 or mode eq 3
background:
if depth eq 16 and onePlane
        mov ax,background16
        mov [edi],ax
else
        mov [edi],ah
endif
endif
advance:
        inc edi
if depth eq 16
        inc edi
endif
        dec edx
        or edx,edx
        jnz next_pixel
if depth eq 16
        add edi,[esp]
else
        add edi,[ebp+8]
endif
        dec ecx
        or ecx,ecx
        jnz next_row
        jmp finished
endm

draw_glyph macro depth,onePlane
        local foreground,opaque,with_shadow,all_colors,finished
if depth eq 16
        push esi
        push edi
        push ebp
        add esp,16
else
        push ebp
        mov ebp,esp
        push esi
        push edi
endif
        mov esi,edx
        mov edi,eax
if depth eq 16
if onePlane
        cache_color _gFGColor,foreground16
        cache_color _gBGColor,background16
        cache_color _gSGColor,shadow16
else
        mov ebp,_gFontPal16
        add ebp,03e00h
endif
endif
        mov al,_gFontMode
        cmp al,0
        je foreground
        cmp al,1
        je opaque
        cmp al,2
        je with_shadow
        jmp all_colors
finished:
if depth eq 16
        sub esp,16
        pop ebp
        pop edi
        pop esi
else
        pop edi
        pop esi
        mov esp,ebp
        pop ebp
endif
        ret 8
foreground:
        glyph_rows depth,onePlane,0,finished
opaque:
        glyph_rows depth,onePlane,1,finished
with_shadow:
        glyph_rows depth,onePlane,2,finished
all_colors:
        glyph_rows depth,onePlane,3,finished
endm

asm_DrawChar1Plane_ proc near
        draw_glyph 8,1
asm_DrawChar1Plane_ endp
asm_DrawCharColor_ proc near
        draw_glyph 8,0
asm_DrawCharColor_ endp
asm_DrawChar1Plane16_ proc near
        draw_glyph 16,1
asm_DrawChar1Plane16_ endp
asm_DrawCharColor16_ proc near
        draw_glyph 16,0
asm_DrawCharColor16_ endp
end
