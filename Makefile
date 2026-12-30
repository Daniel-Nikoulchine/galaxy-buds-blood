PREFIX ?= $(HOME)/.local
APP := galaxy-buds-blood

LUA ?= lua
DEPS := gtk4 gtk4-layer-shell-0 bluez libpipewire-0.3 $(LUA) json-glib-1.0 libcrypto

.PHONY: all check install package uninstall clean configure
all: buds

configure:
	python3 tools/configure.py $(DEPS)

.build/blood/package.blood: configure

buds: .build/blood/package.blood $(wildcard src/*.blood native/*.c native/*.h assets/* assets/line/*)
	cd .build/blood && blood build --release -o ../../buds

clean:
	rm -rf .build dist
	rm -f buds $(APP)-linux-x86_64.tar.gz

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/$(APP)" "$(DESTDIR)$(PREFIX)/bin/buds-control" \
		"$(DESTDIR)$(PREFIX)/share/icons/hicolor/144x144/apps/$(APP).png" \
		"$(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop"

check: storage-test buds
	sh tests/routing.sh
	blood check
	python3 tools/lint.py
	cd .build/blood && blood test
	python3 tests/firmware.py
	clang -std=c23 -Wall -Wextra -Werror -fsyntax-only $$(pkg-config --cflags $(DEPS)) native/*.c

install: buds
	$(MAKE) install-prebuilt

install-prebuilt:
	install -Dm755 buds "$(DESTDIR)$(PREFIX)/bin/$(APP)"
	install -Dm755 packaging/buds-control "$(DESTDIR)$(PREFIX)/bin/buds-control"
	install -Dm644 assets/icon.png "$(DESTDIR)$(PREFIX)/share/icons/hicolor/144x144/apps/$(APP).png"
	install -Dm644 packaging/$(APP).desktop "$(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop"

package: buds
	tar --sort=name --owner=0 --group=0 --mtime=@0 --exclude=__pycache__ -czf $(APP)-linux-x86_64.tar.gz --transform='s,^,$(APP)/,' buds $(SOURCES)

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

VERSION := $(shell awk -F'"' '/version:/{print $$2; exit}' package.blood)
SOURCES := Makefile README.md LICENSE package.blood assets native packaging src tests tools
.PHONY: install-prebuilt packages aur appimage flatpak source-archive package-test
packages: aur appimage flatpak
	cp $(APP)-linux-x86_64.tar.gz dist/
	cd dist && tar --sort=name --mtime=@0 --owner=0 --group=0 -czf $(APP)-$(VERSION)-aur.tar.gz aur
	cd dist && sha256sum $(APP)-$(VERSION)-source.tar.gz $(APP)-linux-x86_64.tar.gz \
		$(APP)-$(VERSION)-aur.tar.gz $(APP)-$(VERSION)-x86_64.AppImage $(APP)-$(VERSION)-x86_64.flatpak \
		$(APP)-$(VERSION)-1-x86_64.pkg.tar.zst $(APP)-bin-$(VERSION)-1-x86_64.pkg.tar.zst > SHA256SUMS

source-archive:
	mkdir -p dist
	tar --sort=name --owner=0 --group=0 --mtime=@0 --exclude=__pycache__ --transform='s,^,$(APP)/,' -czf dist/$(APP)-$(VERSION)-source.tar.gz $(SOURCES)

aur: package source-archive
	bash packaging/aur/build.sh $(VERSION)

appimage: buds
	bash packaging/appimage/build.sh $(VERSION)

flatpak: buds
	bash packaging/flatpak/build.sh $(VERSION)

package-test: packages
	bash tests/packages.sh $(VERSION)
