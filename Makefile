## Makefile raíz: compila y levanta todos los módulos en orden.
## Cada módulo corre en su propio directorio (configs y logs son relativos)
## y en su propia terminal para ver la traza por separado.

MODULES   := utils kernel_memory kernel_scheduler memory_stick io swap cpu
TERMINAL  := gnome-terminal
PRC       := PLANI_PRE_0.prc
STICK_SIZE := 10000000
DELAY     := 2

.PHONY: all build run clean $(MODULES)

all: build

# --- Compilación ---
build:
	@for m in $(MODULES); do \
		echo ">> make en $$m"; \
		$(MAKE) -C $$m || exit 1; \
	done

$(MODULES):
	$(MAKE) -C $@

# --- Ejecución en orden ---
# define: $(1)=carpeta  $(2)=binario  $(3)=args
define LAUNCH
	$(TERMINAL) --working-directory=$(CURDIR)/$(1) --title="$(2)" \
		-- bash -c './bin/$(2) $(3); exec bash'
	sleep $(DELAY)
endef

run: build
	$(call LAUNCH,kernel_memory,kernel_memory,kernel_memory.config)
	$(call LAUNCH,kernel_scheduler,kernel_scheduler,kernel_scheduler.config $(PRC))
	$(call LAUNCH,memory_stick,memory_stick,stick.config $(STICK_SIZE))
	$(call LAUNCH,io,io,io.config STDIN)
	$(call LAUNCH,io,io,io.config STDOUT)
	$(call LAUNCH,io,io,io.config SLEEP)
	$(call LAUNCH,swap,swap,swap.config)
	$(call LAUNCH,cpu,cpu,cpu.config)
	@echo ">> Todos los módulos lanzados."

# --- Limpieza ---
clean:
	@for m in $(MODULES); do $(MAKE) -C $$m clean || true; done
