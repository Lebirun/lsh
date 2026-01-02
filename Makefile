.POSIX:



.SUFFIXES:



OUTDIR?=.build



include $(OUTDIR)/config.mk



AR = i686-elf-ar







INCLUDE=-Iinclude







public_includes=\
		include/lsh/arithm.h \
		include/lsh/array.h \
		include/lsh/ast.h \
		include/lsh/buffer.h \
		include/lsh/builtin.h \
		include/lsh/entry.h \
		include/lsh/hashtable.h \
		include/lsh/parser.h \
		include/lsh/shell.h







tests=\
		test/args.sh \
		test/arithm.sh \
		test/async.sh \
		test/case.sh \
		test/command.sh \
		test/for.sh \
		test/function.sh \
		test/if.sh \
		test/loop.sh \
		test/pipeline.sh \
		test/read.sh \
		test/readonly.sh \
		test/redir.sh \
		test/return.sh \
		test/subshell.sh \
		test/syntax.sh \
		test/ulimit.sh \
		test/word.sh







include $(OUTDIR)/cppcache







.SUFFIXES: .c .o







.c.o:



	@mkdir -p $$(dirname "$@")



	@printf 'CC\t$@\n'



	@touch $(OUTDIR)/cppcache



	@grep $< $(OUTDIR)/cppcache >/dev/null || $(CPP) $(INCLUDE) -MM -MT $@ $< >> $(OUTDIR)/cppcache



	@$(CC) -c $(CFLAGS) $(INCLUDE) -o $@ $<







lsh_objects ?= $(OUTDIR)/main.o $(OUTDIR)/frontend/basic.o







$(OUTDIR)/main.o: main.c



	@mkdir -p $$(dirname "$@")



	@printf 'CC     $@\n'



	@touch $(OUTDIR)/cppcache



	@grep $< $(OUTDIR)/cppcache >/dev/null || $(CPP) $(INCLUDE) -MM -MT $@ $< >> $(OUTDIR)/cppcache



	@$(CC) -c $(CFLAGS) $(INCLUDE) -o $@ $<







$(OUTDIR)/frontend/basic.o: frontend/basic.c



	@mkdir -p $$(dirname "$@")



	@printf 'CC     $@\n'



	@touch $(OUTDIR)/cppcache



	@grep $< $(OUTDIR)/cppcache >/dev/null || $(CPP) $(INCLUDE) -MM -MT $@ $< >> $(OUTDIR)/cppcache



	@$(CC) -c $(CFLAGS) $(INCLUDE) -o $@ $<







$(OUTDIR)/liblsh.a: $(liblsh_objects)



	@printf 'AR\t$@\n'



	@$(AR) -csr $@ $(liblsh_objects)







liblsh.so.$(SOVERSION): $(OUTDIR)/liblsh.a



	@printf 'LD\t$@\n'



	@$(CC) -shared $(LDFLAGS) -o $@ $(OUTDIR)/liblsh.a







$(OUTDIR)/lsh.pc:



	@printf 'MKPC\t$@\n'



	@PREFIX=$(PREFIX) ./mkpc $@







lsh: $(OUTDIR)/liblsh.a $(lsh_objects)



	@printf 'CCLD\t$@\n'



	@$(CC) -o $@ $(LDFLAGS) $(lsh_objects) $(liblsh_objects) $(OUTDIR)/liblsh.a $(LIBS)







highlight: $(OUTDIR)/liblsh.a $(highlight_objects)



	@printf 'CCLD\t$@\n'



	@$(CC) -o $@ $(LDFLAGS) $(highlight_objects) $(OUTDIR)/liblsh.a $(LIBS)







check: lsh $(tests)
	@for t in $(tests); do printf '%-30s... ' "$$t" && LSH=./lsh REF_SH=$${REF_SH:-sh} ./test/harness.sh $$t >/dev/null && echo OK || echo FAIL; done







install: lsh liblsh.so.$(SOVERSION) $(OUTDIR)/lsh.pc



	mkdir -p $(BINDIR) $(LIBDIR) $(INCDIR)/lsh $(PCDIR)



	install -m755 lsh $(BINDIR)/lsh



	install -m755 liblsh.so.$(SOVERSION) $(LIBDIR)/liblsh.so.$(SOVERSION)



	for inc in $(public_includes); do install -m644 $$inc $(INCDIR)/lsh/$$(basename $$inc); done



	install -m644 $(OUTDIR)/lsh.pc $(PCDIR)/lsh.pc







uninstall:



	rm -f $(BINDIR)/lsh



	rm -f $(LIBDIR)/liblsh.so.$(SOVERSION)



	for inc in $(public_includes); do rm -f $(INCDIR)/lsh/$$(basename $$inc); done



	rm -f $(PCDIR)/lsh.pc







clean:
	rm -rf $(liblsh_objects) $(lsh_objects) $(highlight_objects) lsh highlight liblsh.so.$(SOVERSION) $(OUTDIR)/lsh.pc







mrproper: clean



	rm -rf $(OUTDIR)







.PHONY: all install clean check



