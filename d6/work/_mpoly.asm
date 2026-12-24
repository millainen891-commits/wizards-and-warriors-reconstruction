.386
.model flat
extrn _gPal16:dword

public asm_TriChunk_,asm_TriChunkMasked_,asm_TriChunkSM_,asm_TriChunkSM_NoZ_
public asm_TriChunkTL50_,asm_TriChunkTL12_,asm_TriChunkTL25_,asm_TriChunkTL37_
public asm_TriChunkTL62_,asm_TriChunkTL75_,asm_TriChunkTL87_
public asm_TriChunkTL50M_,asm_TriChunkTL12M_,asm_TriChunkTL87M_,asm_TriChunkTL37M_
public asm_TriChunkTL25M_,asm_TriChunkTL75M_,asm_TriChunkTL62M_
public asm_TriChunkAlpha_,asm_TriChunkAlpha_555_,asm_TriChunkAlphaFade_,asm_TriChunkAlphaFade_555_
public asm_TriChunkTranslucent_,asm_TriChunkTranslucent_555_
public asm_TriChunkSM_555_,asm_TriChunkSM_NoZ_555_
public asm_TriChunkTL50_555_,asm_TriChunkTL12_555_,asm_TriChunkTL25_555_,asm_TriChunkTL37_555_
public asm_TriChunkTL62_555_,asm_TriChunkTL75_555_,asm_TriChunkTL87_555_
public _dudy,_dvdy,_dzdy,_dudx
public _dvdx,_dzdx
public _left_v,_left_u,_left_x,_left_z
public _lightTable,_bmpSurf,_bmpWidth,_destPtr
public _zbufPtr,_destRowBytes,_zbufRowBytes,_shadowVal
public _transVal,_chunkHeight
public _left_height,_left_xStep,_left_num,_left_den
public _left_errorTerm,_left_uStep,_left_vStep,_left_zStep
public _right_height,_right_x,_right_xStep,_right_num
public _right_den,_right_errorTerm,foo,bar
public bar2,bar3,zbufval,red
public green,blue,src,dst
public weight,weight_comp,_xintSteps,_xfracSteps
public _uvintSteps,_uvfracSteps,_fracVal,_srcPtr
public asm_TriChunkTL50M_555_,asm_TriChunkTL12M_555_
public _a_fadeValue
public asm_TriChunkTL87M_555_,asm_TriChunkTL37M_555_,asm_TriChunkTL25M_555_,asm_TriChunkTL75M_555_
public asm_TriChunkTL62M_555_

.data
state macro field
field   dd 0
endm

state _dudx
state _dvdx
state _dzdx
state _dudy
state _dvdy
state _dzdy
state _left_height
state _left_x
state _left_xStep
state _left_num
state _left_den
state _left_errorTerm
state _left_u
state _left_v
state _left_z
state _left_uStep
state _left_vStep
state _left_zStep
state _right_height
state _right_x
state _right_xStep
state _right_num
state _right_den
state _right_errorTerm
state _lightTable
state _bmpSurf
state _bmpWidth
state _destPtr
state _zbufPtr
state _destRowBytes
state _zbufRowBytes
state _shadowVal
state _transVal
state _chunkHeight
state _a_fadeValue
state foo
state bar
state bar2
state bar3
state zbufval
state red
state green
state blue
state src
state dst
state weight
state weight_comp
spanPixels dd 0
state _xintSteps
state _xfracSteps
state _uvintSteps
state _uvfracSteps
state _fracVal
state _srcPtr

.code
opaque  equ 0
half    equ 4
shadow  equ 8
alpha   equ 9
faded   equ 10
uniform equ 11

texture_color macro masked, skip
        movzx   ecx,byte ptr [esi]
        if masked
        or      ecx,ecx
        jz      skip
        endif
        mov     cx,[ebp+ecx*2]
endm

mix_term macro source, bits, places
        and     source,bits
        if places
        shr     source,places
        endif
        add     ecx,source
endm

blend_pixel macro amount, masked, skip, mask2, mask4, mask8
        if amount eq half
        mov     bar,ecx
        mov     cx,[edi]
        mov     foo,ecx
        texture_color masked,skip
        and     ecx,mask2
        mix_term foo,mask2,0
        shr     ecx,1
        mov     [edi],cx
        mov     ecx,bar
        else
        if (amount eq 2) or (amount eq 6)
        mov     bar2,ecx
        else
        mov     zbufval,ecx
        endif
        movzx   ecx,word ptr [edi]
        mov     foo,ecx
        if (amount eq 1) or (amount eq 2) or (amount eq 3) or (amount eq 5)
        mov     bar,ecx
        endif
        if amount eq 1
        mov     bar2,ecx
        endif
        texture_color masked,skip
        if amount eq 1
        and     ecx,mask8
        shr     ecx,2
        mix_term foo,mask2,0
        mix_term bar,mask4,1
        mix_term bar2,mask8,2
        elseif amount eq 2
        and     ecx,mask4
        shr     ecx,1
        mix_term foo,mask2,0
        mix_term bar,mask4,1
        elseif amount eq 3
        mov     bar2,ecx
        and     ecx,mask8
        shr     ecx,2
        mix_term bar2,mask4,1
        mix_term foo,mask2,0
        mix_term bar,mask8,2
        elseif amount eq 5
        mov     bar2,ecx
        and     ecx,mask8
        shr     ecx,2
        mix_term bar2,mask2,0
        mix_term foo,mask4,1
        mix_term bar,mask8,2
        elseif amount eq 6
        mov     bar,ecx
        and     ecx,mask2
        mix_term foo,mask4,1
        mix_term bar,mask4,1
        elseif amount eq 7
        if mask2 eq 07bdeh
        mov     bar2,ecx
        mov     bar,ecx
        and     ecx,mask8
        shr     ecx,2
        mix_term bar2,mask2,0
        mix_term bar,mask4,1
        else
        mov     bar,ecx
        mov     bar2,ecx
        and     ecx,mask4
        shr     ecx,1
        mix_term bar2,mask2,0
        mix_term bar,mask8,2
        endif
        mix_term foo,mask8,2
        endif
        shr     ecx,1
        mov     [edi],cx
        if (amount eq 2) or (amount eq 6)
        mov     ecx,bar2
        else
        mov     ecx,zbufval
        endif
        endif
        mov     [ebx],cx
endm

shadow_term macro component, shift, bits, strength
        local   skip
        mov     ecx,_shadowVal
        and     ecx,strength
        jz      skip
        and     component,bits
        shr     component,shift
        if strength eq 4
        mov     ecx,component
        else
        mov     ecx,foo
        add     ecx,component
        endif
        mov     foo,ecx
skip:
endm

shadow_pixel macro writeDepth,skip,mask2,mask4,mask8
        mov     zbufval,ecx
        movzx   ecx,byte ptr [esi]
        or      ecx,ecx
        jz      skip
        mov     cx,[edi]
        mov     bar,ecx
        mov     bar2,ecx
        mov     bar3,ecx
        mov     foo,0
        shadow_term bar,1,mask2,4
        shadow_term bar2,2,mask4,2
        shadow_term bar3,3,mask8,1
        mov     ecx,foo
        mov     [edi],cx
        mov     ecx,zbufval
        if writeDepth
        mov     [ebx],cx
        endif
endm

channel macro channelValue,maskBits,shift,store
        mov     ecx,src
        and     ecx,maskBits
        if shift
        shr     ecx,shift
        endif
        imul    ecx,weight
        mov     channelValue,ecx
        mov     ecx,dst
        and     ecx,maskBits
        if shift
        shr     ecx,shift
        endif
        imul    ecx,weight_comp
        add     ecx,channelValue
        shr     ecx,8
        if store
        mov     channelValue,ecx
        endif
endm

alpha_pixel macro mode,rgb555,skip
        mov     zbufval,ecx
        movzx   ecx,word ptr [edi]
        mov     dst,ecx
        movzx   ecx,byte ptr [esi]
        if mode eq faded
        mov     bar2,ecx
        else
        or      ecx,ecx
        if (mode eq alpha) or rgb555
        mov     weight,ecx
        endif
        jz      skip
        endif
        mov     cx,[ebp+ecx*2]
        mov     src,ecx
        if mode eq faded
        mov     ecx,bar2
        sub     ecx,_a_fadeValue
        cmp     ecx,0
        jle     skip
        mov     weight,ecx
        elseif mode eq uniform
        mov     ecx,_transVal
        mov     weight,ecx
        endif
        if rgb555 and (mode ne faded)
        mov     ecx,255
        else
        mov     ecx,256
        endif
        sub     ecx,weight
        mov     weight_comp,ecx
        channel blue,01fh,0,1
        if rgb555
        channel green,03e0h,5,1
        channel red,07c00h,10,0
        shl     ecx,5
        add     ecx,green
        shl     ecx,5
        add     ecx,blue
        else
        channel green,07c0h,6,1
        channel red,0f800h,11,0
        shl     ecx,5
        or      ecx,green
        shl     ecx,6
        or      ecx,blue
        endif
        mov     [edi],cx
        mov     ecx,zbufval
        if (mode eq alpha) and rgb555
        mov     [ebx],cx
        endif
endm

advance_uv macro fracStep,intStep
        local   no_wrap
        mov     ecx,fracStep
        add     _fracVal,ecx
        mov     ecx,intStep
        adc     _srcPtr,ecx
        test    _fracVal,08000h
        jz      no_wrap
        mov     ecx,_bmpWidth
        add     _srcPtr,ecx
        and     _fracVal,0ffff7fffh
no_wrap:
endm

next_row macro
        local   left_done,right_done
        mov     ecx,_left_xStep
        add     _left_x,ecx
        dec     _left_height
        advance_uv _uvfracSteps,_uvintSteps
        mov     ecx,_left_zStep
        add     _left_z,ecx
        mov     ecx,_left_num
        add     ecx,_left_errorTerm
        mov     _left_errorTerm,ecx
        cmp     ecx,_left_den
        jl      left_done
        inc     _left_x
        advance_uv _xfracSteps,_xintSteps
        mov     ecx,_dzdx
        add     _left_z,ecx
        mov     ecx,_left_den
        sub     _left_errorTerm,ecx
left_done:
        mov     ecx,_right_xStep
        add     _right_x,ecx
        dec     _right_height
        mov     ecx,_right_num
        add     ecx,_right_errorTerm
        mov     _right_errorTerm,ecx
        cmp     ecx,_right_den
        jl      right_done
        inc     _right_x
        mov     ecx,_right_den
        sub     _right_errorTerm,ecx
right_done:
        mov     ecx,_destRowBytes
        add     _destPtr,ecx
        mov     ecx,_zbufRowBytes
        add     _zbufPtr,ecx
endm

raster macro routine,mode,masked,rgb555,writeDepth
        local row,pixel,step_pixel,no_wrap,finish_row,done
routine proc near
        push    ebx
        push    ecx
        push    edx
        push    esi
        push    edi
        push    ebp
        cmp     _chunkHeight,0
        jle     done
        mov     ebp,_lightTable
        shl     ebp,9
        add     ebp,_gPal16
row:
        mov     ecx,_right_x
        sub     ecx,_left_x
        jz      finish_row
        mov     spanPixels,ecx
        mov     esi,_srcPtr
        mov     eax,_fracVal
        mov     edi,_destPtr
        add     edi,_left_x
        add     edi,_left_x
        mov     ebx,_zbufPtr
        add     ebx,_left_x
        add     ebx,_left_x
        mov     edx,_left_z
pixel:
        mov     ecx,edx
        shr     ecx,16
        cmp     cx,[ebx]
        jbe     step_pixel
        if mode eq opaque
        if masked
        texture_color masked,step_pixel
        mov     [edi],cx
        mov     ecx,edx
        shr     ecx,16
        mov     [ebx],cx
        else
        mov     [ebx],cx
        texture_color 0,step_pixel
        mov     [edi],cx
        endif
        elseif mode eq shadow
        if rgb555
        shadow_pixel writeDepth,step_pixel,07bdeh,0739ch,06318h
        else
        shadow_pixel writeDepth,step_pixel,0f79eh,0e71ch,0c618h
        endif
        elseif mode ge alpha
        alpha_pixel mode,rgb555,step_pixel
        else
        if rgb555
        blend_pixel mode,masked,step_pixel,07bdeh,0739ch,06318h
        else
        blend_pixel mode,masked,step_pixel,0f79eh,0e71ch,0c618h
        endif
        endif
step_pixel:
        add     edx,_dzdx
        add     eax,_xfracSteps
        adc     esi,_xintSteps
        test    ah,080h
        jz      no_wrap
        add     esi,_bmpWidth
        and     ah,07fh
no_wrap:
        add     edi,2
        add     ebx,2
        dec     spanPixels
        jnz     pixel
finish_row:
        next_row
        dec     _chunkHeight
        jnz     row
done:
        pop     ebp
        pop     edi
        pop     esi
        pop     edx
        pop     ecx
        pop     ebx
        ret
routine endp
endm

raster asm_TriChunk_,opaque,0,0,1
raster asm_TriChunkMasked_,opaque,1,0,1
raster asm_TriChunkSM_,shadow,1,0,1
raster asm_TriChunkSM_NoZ_,shadow,1,0,0
raster asm_TriChunkTL50_,4,0,0,1
raster asm_TriChunkTL50M_,4,1,0,1
raster asm_TriChunkTL12_,1,0,0,1
raster asm_TriChunkTL12M_,1,1,0,1
raster asm_TriChunkTL25_,2,0,0,1
raster asm_TriChunkTL25M_,2,1,0,1
raster asm_TriChunkTL37_,3,0,0,1
raster asm_TriChunkTL37M_,3,1,0,1
raster asm_TriChunkTL62_,5,0,0,1
raster asm_TriChunkTL62M_,5,1,0,1
raster asm_TriChunkTL75_,6,0,0,1
raster asm_TriChunkTL75M_,6,1,0,1
raster asm_TriChunkTL87_,7,0,0,1
raster asm_TriChunkTL87M_,7,1,0,1
raster asm_TriChunkAlpha_,alpha,1,0,0
raster asm_TriChunkAlpha_555_,alpha,1,1,1
raster asm_TriChunkAlphaFade_,faded,1,0,0
raster asm_TriChunkAlphaFade_555_,faded,1,1,0
raster asm_TriChunkTranslucent_,uniform,1,0,0
raster asm_TriChunkTranslucent_555_,uniform,1,1,0
raster asm_TriChunkSM_555_,shadow,1,1,1
raster asm_TriChunkSM_NoZ_555_,shadow,1,1,0
raster asm_TriChunkTL50_555_,4,0,1,1
raster asm_TriChunkTL50M_555_,4,1,1,1
raster asm_TriChunkTL12_555_,1,0,1,1
raster asm_TriChunkTL12M_555_,1,1,1,1
raster asm_TriChunkTL25_555_,2,0,1,1
raster asm_TriChunkTL25M_555_,2,1,1,1
raster asm_TriChunkTL37_555_,3,0,1,1
raster asm_TriChunkTL37M_555_,3,1,1,1
raster asm_TriChunkTL62_555_,5,0,1,1
raster asm_TriChunkTL62M_555_,5,1,1,1
raster asm_TriChunkTL75_555_,6,0,1,1
raster asm_TriChunkTL75M_555_,6,1,1,1
raster asm_TriChunkTL87_555_,7,0,1,1
raster asm_TriChunkTL87M_555_,7,1,1,1
end
