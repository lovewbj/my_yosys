
OBJS += techlibs/pango/synth_pango.o
OBJS += techlibs/pango/score.o
OBJS += techlibs/pango/lutmerger.o
OBJS += techlibs/pango/lut.o
OBJS += techlibs/pango/lutset.o

$(eval $(call add_share_file,share/pango,techlibs/pango/pango_lib.v))
$(eval $(call add_share_file,share/pango,techlibs/pango/pango_sim.v))


