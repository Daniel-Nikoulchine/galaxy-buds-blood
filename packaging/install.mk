PREFIX ?= $(HOME)/.local
APP := galaxy-buds-blood

.PHONY: install-prebuilt
install-prebuilt:
	install -Dm755 buds "$(DESTDIR)$(PREFIX)/bin/$(APP)"
	install -Dm755 lib/libwgpu_native.so "$(DESTDIR)$(PREFIX)/lib/$(APP)/libwgpu_native.so"
	install -Dm755 packaging/buds-control "$(DESTDIR)$(PREFIX)/bin/buds-control"
	install -Dm644 assets/icon.png "$(DESTDIR)$(PREFIX)/share/icons/hicolor/144x144/apps/$(APP).png"
	install -Dm644 packaging/$(APP).desktop "$(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop"
