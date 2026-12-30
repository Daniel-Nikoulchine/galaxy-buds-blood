PREFIX ?= $(HOME)/.local
APP := galaxy-buds-blood

.PHONY: all check install package
all: buds

buds: package.blood $(wildcard src/*.blood native/*.c native/*.h assets/*)
	blood build --release -o $@

check: storage-test
	sh tests/routing.sh
	blood check
	blood lint
	blood test
	clang -std=c23 -Wall -Wextra -Werror -fsyntax-only $$(pkg-config --cflags gtk4 gtk4-layer-shell-0 bluez libpipewire-0.3 lua json-glib-1.0) native/*.c

install: buds
	install -Dm755 buds "$(DESTDIR)$(PREFIX)/bin/$(APP)"
	install -Dm755 packaging/buds-control "$(DESTDIR)$(PREFIX)/bin/buds-control"
	install -Dm644 assets/icon.png "$(DESTDIR)$(PREFIX)/share/icons/hicolor/144x144/apps/$(APP).png"
	install -Dm644 packaging/$(APP).desktop "$(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop"

package: buds
	tar -czf $(APP)-linux-x86_64.tar.gz --transform='s,^,$(APP)/,' buds Makefile README.md LICENSE package.blood assets native packaging src tests tools

.PHONY: desktop-test
desktop-test: buds
	sh tests/tools.sh
	env -u WAYLAND_DISPLAY XDG_CURRENT_DESKTOP=generic xvfb-run -a dbus-run-session -- env BUDS_TEST_BUS=private python tests/desktop.py

.PHONY: storage-test
storage-test:
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT; \
	sh tests/blood-lib.sh "$$temp" storage; \
	clang -std=c23 -Wall -Wextra -Werror tests/storage.c native/desktop.c native/compat.c "$$temp/callbacks.a" -lm $$(pkg-config --cflags --libs gtk4 json-glib-1.0) -o "$$temp/test"; \
	XDG_CONFIG_HOME="$$temp/config" XDG_STATE_HOME="$$temp/state" "$$temp/test"
