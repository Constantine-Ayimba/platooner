# if out/config.py exists, we can also create command line scripts for running simulations
ADDL_TARGETS =
ifeq ($(wildcard out/config.py),)
else
    ADDL_TARGETS += run
endif

all: checkmakefiles $(ADDL_TARGETS)
	@cd src && $(MAKE)

# command line scripts
run: % : src/scripts/%.in.py out/config.py
	@echo "Creating script \"./$@\""
	@head -n1 "$<" > "$@"
	@cat out/config.py >> "$@"
	@tail -n+2 "$<" >> "$@"
	@chmod a+x "$@"

clean: checkmakefiles
	@cd src && $(MAKE) clean

cleanall: checkmakefiles
	@cd src && $(MAKE) MODE=release clean
	@cd src && $(MAKE) MODE=debug clean
	@rm -f src/Makefile

checkmakefiles:
	@if [ ! -f src/Makefile ]; then \
	echo; \
	echo '======================================================================='; \
	echo 'src/Makefile does not exist. Please use "./configure" to generate it!'; \
	echo '======================================================================='; \
	echo; \
	exit 1; \
	fi
