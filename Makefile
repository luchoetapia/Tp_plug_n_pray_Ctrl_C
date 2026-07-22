## Makefile raíz: compila y levanta todos los módulos en orden.
## Cada módulo corre en su propio directorio (configs y logs son relativos)
## y en su propia terminal para ver la traza por separado.

MODULES   := utils kernel_memory kernel_scheduler memory_stick io swap cpu
TERMINAL  ?= $(shell command -v gnome-terminal 2>/dev/null || command -v xfce4-terminal 2>/dev/null || command -v konsole 2>/dev/null || command -v x-terminal-emulator 2>/dev/null || command -v xterm 2>/dev/null)
PRC       := PHP.prc
STICK_SIZE := 16
STICK_SIZE_2 := 16
DELAY     := 2

.PHONY: all build run valgrind clean $(MODULES)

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
	@if [ -n "$$DISPLAY" ] && [ -n "$(TERMINAL)" ]; then \
		case "$$(basename "$(TERMINAL)")" in \
			gnome-terminal) "$(TERMINAL)" --working-directory="$(CURDIR)/$(1)" --title="$(2)" -- bash -lc '$(4)./bin/$(2) $(3); exec bash' ;; \
			xfce4-terminal) "$(TERMINAL)" --working-directory="$(CURDIR)/$(1)" --title="$(2)" -e "bash -lc '$(4)./bin/$(2) $(3); exec bash'" ;; \
			konsole) "$(TERMINAL)" --workdir "$(CURDIR)/$(1)" -p tabtitle="$(2)" -e bash -lc '$(4)./bin/$(2) $(3); exec bash' ;; \
			xterm) "$(TERMINAL)" -T "$(2)" -e "bash -lc 'cd \"$(CURDIR)/$(1)\"; $(4)./bin/$(2) $(3); exec bash'" ;; \
			*) "$(TERMINAL)" -e "bash -lc 'cd \"$(CURDIR)/$(1)\"; $(4)./bin/$(2) $(3); exec bash'" ;; \
		esac; \
	else \
		echo ">> Sin terminal grafica disponible. Lanzando $(2) en background."; \
		(cd "$(CURDIR)/$(1)" && $(4)./bin/$(2) $(3)) > "$(CURDIR)/$(1)/$(2).out" 2>&1 & \
		echo $$! > "$(CURDIR)/$(1)/$(2).pid"; \
	fi
	sleep $(DELAY)
endef

run: build
	$(call LAUNCH,kernel_memory,kernel_memory,kernel_memory.config)
	$(call LAUNCH,kernel_scheduler,kernel_scheduler,kernel_scheduler.config $(PRC))
	$(call LAUNCH,memory_stick,memory_stick,stick.config $(STICK_SIZE))
	$(call LAUNCH,memory_stick,memory_stick,stick_2.config $(STICK_SIZE_2))
	$(call LAUNCH,io,io,io.config STDIN)
	$(call LAUNCH,io,io,io.config STDOUT)
	$(call LAUNCH,io,io,io.config SLEEP)
	$(call LAUNCH,swap,swap,swap.config)
	$(call LAUNCH,cpu,cpu,cpu.config)
	@echo ">> Todos los módulos lanzados."

valgrind: build
	$(call LAUNCH,kernel_memory,kernel_memory,kernel_memory.config,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_kernel_memory.log )
	$(call LAUNCH,kernel_scheduler,kernel_scheduler,kernel_scheduler.config $(PRC),valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_kernel_scheduler.log )
	$(call LAUNCH,memory_stick,memory_stick,stick.config $(STICK_SIZE),valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_stick.log )
	$(call LAUNCH,memory_stick,memory_stick,stick_2.config $(STICK_SIZE_2),valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_stick_2.log )
	$(call LAUNCH,io,io,io.config STDIN,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_io_stdin.log )
	$(call LAUNCH,io,io,io.config STDOUT,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_io_stdout.log )
	$(call LAUNCH,io,io,io.config SLEEP,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_io_sleep.log )
	$(call LAUNCH,swap,swap,swap.config,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_swap.log )
	$(call LAUNCH,cpu,cpu,cpu.config,valgrind --leak-check=full --track-origins=yes --log-file=$(CURDIR)/vg_cpu.log )
	@echo ">> Todos los módulos lanzados con valgrind. Logs: vg_*.log"

# --- Limpieza ---
clean:
	@for m in $(MODULES); do $(MAKE) -C $$m clean || true; done