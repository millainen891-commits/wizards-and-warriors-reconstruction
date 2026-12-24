.486
.model flat
extrn _gPalette:dword, _gPal16:dword

.data
savedPhase      dd 0
octetsLeft      dd 0
spanPixels      dd 0

.code
public asm_AffineLine_, asm_AffineLineTrans_, new_asm_AffineLine_
public asm_AffineLineLight_, asm_AffineLineLight16ZBuf_, asm_AffineLineLight16ZBufTrans_
public asm_AffineLineLight16_, asm_AffineLineLight16Trans_

pixelCount      equ dword ptr [esp]
sourcePitch     equ dword ptr [esp+4]
destination     equ dword ptr [esp+8]
textureBase     equ dword ptr [esp+12]
lightLevel      equ dword ptr [esp+16]
lightOctets     equ dword ptr [esp+20]
zBuffer         equ dword ptr [esp+12]
zTexture        equ dword ptr [esp+16]
zValue          equ dword ptr [esp+20]
zIncrement      equ dword ptr [esp+24]
zLightLevel     equ dword ptr [esp+28]

start_span macro texture, alignDestination
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        add esp,24
        mov edi,destination
        if alignDestination
                and edi,0fffffffeh
        endif
        mov esi,texture
        and edx,0ffffh
        shl edx,16
        and eax,0ffffh
        sar eax,1
        or eax,edx
        mov edx,ebx
        sar edx,16
        imul edx,sourcePitch
        mov ebp,ecx
        sar ebp,16
        add edx,ebp
        shl ecx,16
        and ecx,0ffff0000h
        and ebx,0ffffh
        sar ebx,1
        or ebx,ecx
endm

end_span macro argumentBytes
        sub esp,24
        pop ebp
        pop edi
        pop esi
        pop ecx
        pop ebx
        ret argumentBytes
endm

advance_uv macro
        add eax,ebx
        adc esi,edx
endm

cross_row macro pitch
        local same_row
        test ah,80h
        jz same_row
        add esi,pitch
        and ah,7fh
same_row:
endm

copy_index macro transparent
        local skip_index
        mov cl,[esi]
        advance_uv
        if transparent
                or cl,cl
                jz skip_index
        endif
        mov [edi],cl
skip_index:
        cross_row sourcePitch
        inc edi
endm

plain_span macro transparent
        local draw_pixel
        start_span textureBase,0
        mov ebp,pixelCount
draw_pixel:
        copy_index transparent
        dec ebp
        or ebp,ebp
        jnz draw_pixel
        end_span 16
endm

asm_AffineLine_ proc near
        plain_span 0
asm_AffineLine_ endp

asm_AffineLineTrans_ proc near
        plain_span 1
asm_AffineLineTrans_ endp

gather_byte macro
        mov cl,[esi]
        shl ecx,8
        advance_uv
        cross_row ebp
endm

pack_four macro displacement
        gather_byte
        gather_byte
        gather_byte
        mov cl,[esi]
        advance_uv
        bswap ecx
        mov [edi+displacement],ecx
        cross_row ebp
endm

new_asm_AffineLine_ proc near
        start_span textureBase,1
        mov ebp,pixelCount
        shr ebp,3
        mov [esp+16],ebp
        mov ecx,[esp+16]
        mov ebp,sourcePitch
pack_octets:
        or ecx,ecx
        jz unpack_tail
        mov [esp+16],ecx
        pack_four 0
        pack_four 4
        add edi,8
        mov ecx,[esp+16]
        dec ecx
        jmp pack_octets
unpack_tail:
        mov ebp,pixelCount
        and ebp,7
copy_tail:
        or ebp,ebp
        jz plain_done
        copy_index 0
        dec ebp
        jmp copy_tail
plain_done:
        end_span 16
new_asm_AffineLine_ endp

light_pixel macro pixWidth, transparent, displacement
        local skip_pixel
        if pixWidth eq 2
                xor ecx,ecx
        endif
        mov cl,[esi]
        if transparent
                or cl,cl
                jz skip_pixel
                mov cx,[ebp+ecx*2]
                mov [edi+displacement],cx
skip_pixel:
                advance_uv
        else
                if pixWidth eq 1
                        mov cl,[ebp+ecx]
                        advance_uv
                        mov [edi+displacement],cl
                else
                        mov cx,[ebp+ecx*2]
                        advance_uv
                        mov [edi+displacement],cx
                endif
        endif
        cross_row sourcePitch
endm

light_span macro pixWidth, transparent, blocks, count
        local test_blocks, tail, test_tail, finished
        start_span textureBase,0
        mov ebp,pixelCount
        if pixWidth eq 2 and transparent eq 0
                mov count,ebp
        endif
        shr ebp,3
        mov blocks,ebp
        mov ecx,blocks
        mov ebp,lightLevel
        if pixWidth eq 1
                shl ebp,8
                add ebp,_gPalette
                add ebp,300h
        else
                shl ebp,9
                add ebp,_gPal16
        endif
test_blocks:
        or ecx,ecx
        jz tail
        mov blocks,ecx
        if pixWidth eq 1
                xor ecx,ecx
        endif
        light_pixel pixWidth,transparent,0
        light_pixel pixWidth,transparent,pixWidth
        light_pixel pixWidth,transparent,pixWidth*2
        light_pixel pixWidth,transparent,pixWidth*3
        light_pixel pixWidth,transparent,pixWidth*4
        light_pixel pixWidth,transparent,pixWidth*5
        light_pixel pixWidth,transparent,pixWidth*6
        light_pixel pixWidth,transparent,pixWidth*7
        add edi,pixWidth*8
        mov ecx,blocks
        dec ecx
        jmp test_blocks
tail:
        mov ecx,count
        and ecx,7
test_tail:
        or ecx,ecx
        jz finished
        mov count,ecx
        if pixWidth eq 1
                xor ecx,ecx
        endif
        light_pixel pixWidth,transparent,0
        inc edi
        if pixWidth eq 2
                inc edi
        endif
        mov ecx,count
        dec ecx
        jmp test_tail
finished:
        end_span 20
endm

asm_AffineLineLight_ proc near
        light_span 1,0,lightOctets,pixelCount
asm_AffineLineLight_ endp

depth_span macro transparent
        local test_count, hidden, finished
        start_span zTexture,0
        mov ebp,zLightLevel
        shl ebp,9
        add ebp,_gPal16
        mov ecx,pixelCount
test_count:
        or ecx,ecx
        jz finished
        mov pixelCount,ecx
        mov savedPhase,eax
        mov eax,zBuffer
        mov cx,[eax]
        cmp cx,word ptr [esp+20]
        jg hidden
        if transparent eq 0
                mov ecx,zValue
                mov [eax],cx
        endif
        xor ecx,ecx
        mov cl,[esi]
        if transparent
                or ecx,ecx
                jz hidden
        endif
        mov cx,[ebp+ecx*2]
        mov [edi],cx
        if transparent
                mov ecx,zValue
                mov [eax],cx
        endif
hidden:
        mov ecx,zIncrement
        add zValue,ecx
        inc eax
        inc eax
        mov zBuffer,eax
        mov eax,savedPhase
        advance_uv
        cross_row sourcePitch
        inc edi
        inc edi
        mov ecx,pixelCount
        dec ecx
        jmp test_count
finished:
        end_span 32
endm

asm_AffineLineLight16ZBuf_ proc near
        depth_span 0
asm_AffineLineLight16ZBuf_ endp

asm_AffineLineLight16ZBufTrans_ proc near
        depth_span 1
asm_AffineLineLight16ZBufTrans_ endp

asm_AffineLineLight16_ proc near
        light_span 2,0,octetsLeft,spanPixels
asm_AffineLineLight16_ endp

asm_AffineLineLight16Trans_ proc near
        light_span 2,1,lightOctets,pixelCount
asm_AffineLineLight16Trans_ endp
end
