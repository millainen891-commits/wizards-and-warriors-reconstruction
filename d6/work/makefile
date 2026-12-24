#
# deep6.exe
#
CC     = wcc386
CPP    = wpp386
ASM    = tasm
LINK   = wlink
RC     = wrc

CFLAGS = -zq -bt=nt -mf -5r -fp5 -fpi -s -zp4 -otexan
AFLAGS = /mx

OBJS = deep6.obj terrain.obj model.obj vector.obj trig.obj camera.obj &
       globals.obj palette.obj bitmap.obj assert.obj canvas.obj screen.obj &
       font.obj mousetim.obj rgb16.obj network.obj winmain.obj d6glob.obj &
       blast.obj myscan.obj _font.obj mouse.obj pccreate.obj lmouse.obj &
       menu.obj d6win95.obj frate.obj random.obj graphobj.obj pal16.obj &
       bmp16.obj blt.obj trans.obj _trans.obj tpoly.obj _tpoly.obj &
       mathlib.obj bsp.obj runtime.obj frustum.obj texture.obj &
       sub25616.obj bspfile.obj bspmodel.obj collisio.obj mpoly.obj &
       swcache.obj _swc.obj _mpoly.obj spelleff.obj netcon.obj stars.obj &
       rain.obj particle.obj part_sys.obj d6pc.obj d6spoke.obj monster.obj &
       langutil.obj spells.obj npc.obj combat.obj townhall.obj anim.obj &
       townsmit.obj treasure.obj atmos.obj scenload.obj virtualc.obj &
       atqlist.obj soundefx.obj audioc.obj events.obj textmsg.obj efx.obj &
       olist.obj mdldata.obj bsptex.obj entity.obj collide.obj newclip.obj &
       tpoly2.obj tnew.obj tfast.obj alpha.obj _alpha.obj nav_sys.obj &
       fileutil.obj d6iosys.obj dirfind.obj twad.obj palremap.obj &
       color.obj rpal.obj wlight.obj d6alloc.obj pcmodel.obj playsam.obj &
       compass.obj wclock.obj townhub.obj missile.obj traps.obj genenc.obj &
       pcsttext.obj townavi.obj avi.obj indmovie.obj chardemo.obj &
       _math.obj d_span.obj _span.obj fpufuck.obj _edge.obj warp.obj &
       _zbuf.obj bspobj.obj pathai.obj animtex.obj sprite.obj pmodel.obj &
       drawhull.obj pointlgt.obj bsp_phys.obj obj_phys.obj body.obj &
       checksum.obj pushy.obj trange.obj asets.obj segwrite.obj wcoll.obj &
       conlex.obj cmd.obj palmap.obj towntmpl.obj thirdeye.obj objext.obj &
       pcorders.obj shadowm.obj pctalk.obj smcoll.obj enchants.obj &
       pcmounts.obj mshadow.obj minegrup.obj pal2k.obj pal2048c.obj &
       _modelp.obj dpcon.obj mpconn.obj miptest.obj dynlight.obj &
       rayterr.obj ppdrawl.obj scrncap.obj terbsp.obj guild.obj &
       shopball.obj texlist.obj automap.obj levelmap.obj poly.obj &
       townmage.obj towntvrn.obj towndojo.obj townpawn.obj rotobj.obj &
       jentry.obj journal.obj config.obj pcinvent.obj pcstatus.obj &
       pcspell.obj pcskill.obj sr_game.obj townyard.obj d6string.obj &
       bentname.obj monant.obj newcam.obj dialog.obj cardctrl.obj &
       cardutil.obj llist.obj cardlite.obj smartcam.obj pcstats.obj &
       pixcolor.obj _pixclr.obj sndread.obj fountain.obj wbutton.obj &
       msgreq.obj jhp_part.obj mapobj.obj d3dtimer.obj propefx.obj &
       efxcache.obj pakfile.obj jhpmap.obj BinkVid.obj bspcache.obj &
       sfxcache.obj MP3Play.obj MP3Temp.obj logfile.obj cdprot.obj &
       tracklen.obj cheatkey.obj

deep6.exe : $(OBJS) deep6.lnk deep6.rc
	$(LINK) @deep6
	$(RC) -bt=nt deep6.rc deep6.exe

.c.obj : .AUTODEPEND
	$(CC) $(CFLAGS) $[*

.cpp.obj : .AUTODEPEND
	$(CPP) $(CFLAGS) $[*

.asm.obj :
	$(ASM) $(AFLAGS) $[*

clean : .SYMBOLIC
	del *.obj
	del deep6.exe
