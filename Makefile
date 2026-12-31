include packaging/install.mk
.DEFAULT_GOAL := all


LUA ?= lua
DEPS := gio-2.0 gio-unix-2.0 cairo wayland-client xkbcommon bluez libwebp libpipewire-0.3 $(LUA) json-glib-1.0 libcrypto fontconfig

.PHONY: all check install package uninstall clean configure
all: buds

.PHONY: dev distclean package-xz
dev: configure
	cd .build && BLOOD_CC="$(CURDIR)/tools/cc.sh" blood build blood --dev -o ../buds-dev
	install -Dm755 .build/deps/wgpu/lib/libwgpu_native.so lib/libwgpu_native.so

configure:
	sh tools/pkgui.sh $(BLOOD_SOURCE)
	python3 tools/configure.py $(DEPS)
	python3 tools/artwork.py
	python3 tools/pack_languages.py .build/blood/native
	ln -sfn blood/tests .build/tests

.build/blood/package.blood: configure

buds: .build/blood/package.blood tools/pkgui.sh tools/pkgui.patch tools/cc.sh $(wildcard src/*.blood native/*.c native/*.h assets/* assets/line/*)
	cd .build && BUDS_RELEASE=1 BLOOD_CC="$(CURDIR)/tools/cc.sh" blood build blood --release --opt=s -o ../buds
	install -Dm755 .build/deps/wgpu/lib/libwgpu_native.so lib/libwgpu_native.so

clean:
	rm -rf .build/blood .build/tests .build/workspace.blood dist lib
	rm -f buds-dev $(APP)-linux-x86_64.tar.xz
	rm -f buds $(APP)-linux-x86_64.tar.gz

distclean: clean
	rm -rf .build

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/$(APP)" "$(DESTDIR)$(PREFIX)/bin/buds-control" \
		"$(DESTDIR)$(PREFIX)/share/icons/hicolor/144x144/apps/$(APP).png" \
		"$(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop"
	rm -rf "$(DESTDIR)$(PREFIX)/lib/$(APP)"

check: storage-test tools-test check-app check-native check-routing

.PHONY: check-app check-native check-routing
check-routing:
	sh tests/routing.sh
check-app: buds
	cd .build && blood check blood
	python3 tools/lint.py
	cd .build && BUDS_TEST=1 BLOOD_CC="$(CURDIR)/tools/cc.sh" blood test blood
	python3 tests/firmware.py
check-native:
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT; \
	python3 tools/pack_languages.py "$$temp"; \
	clang -I"$$temp" -std=c23 -Wall -Wextra -Werror -fsyntax-only $$(pkg-config --cflags $(DEPS)) native/*.c

install: buds
	$(MAKE) install-prebuilt

BINARY_FILES := buds lib/libwgpu_native.so packaging/buds-control assets/icon.png packaging/$(APP).desktop LICENSE README.md packaging/README.md packaging/example.lua
BINARY_TAR := tar --sort=name --owner=0 --group=0 --mtime=@0 --transform='s,^packaging/install.mk$$,Makefile,' --transform='s,^,$(APP)/,'

package: buds
	$(BINARY_TAR) -I 'gzip -9n' -cf $(APP)-linux-x86_64.tar.gz packaging/install.mk $(BINARY_FILES)

package-xz: buds
	$(BINARY_TAR) -cJf $(APP)-linux-x86_64.tar.xz packaging/install.mk $(BINARY_FILES)

.PHONY: desktop-test
desktop-test: buds
	env -u WAYLAND_DISPLAY XDG_CURRENT_DESKTOP=generic xvfb-run -a dbus-run-session -- env BUDS_TEST_BUS=private python tests/desktop.py

.PHONY: tools-test
tools-test:
	sh tests/tools.sh

.PHONY: storage-test
storage-test:
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT; \
	sh tests/blood-lib.sh "$$temp" storage; \
	clang -std=c23 -Wall -Wextra -Werror tests/storage.c "$$temp/callbacks.a" -lm $$(pkg-config --cflags --libs gio-2.0 gio-unix-2.0 cairo json-glib-1.0) -o "$$temp/test"; \
	XDG_CONFIG_HOME="$$temp/config" XDG_STATE_HOME="$$temp/state" "$$temp/test"

VERSION := $(shell awk -F'"' '/version:/{print $$2; exit}' package.blood)
SOURCES := Makefile README.md LICENSE package.blood assets native packaging src tests tools
.PHONY: install-prebuilt packages aur appimage flatpak source-archive package-test
packages: aur appimage flatpak
	cp --reflink=auto $(APP)-linux-x86_64.tar.gz dist/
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

package-test: packages archive-test
	bash tests/packages.sh $(VERSION)

.PHONY: archive-test
archive-test: package package-xz
	bash tests/archives.sh
