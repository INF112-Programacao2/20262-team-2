# Alvos complementares; incluir no FINAL do Makefile original:
# -include tools/portatil.mk
# Nao altera os alvos e flags existentes (all, run, debug, clean).
.PHONY: deps gui run-gui demo diagnostico run-cli build-cli

deps:
	bash ./executar.sh --deps

gui:
	bash ./executar.sh --build-gui

run-gui:
	bash ./executar.sh --gui

build-cli:
	bash ./executar.sh --build-cli

run-cli:
	bash ./executar.sh --cli

demo:
	bash ./executar.sh --demo

diagnostico:
	bash ./executar.sh --check
