# Maintainer: Just Some Lazy Fox <justsomelazyfox@gmail.com>
pkgname=turboshot
pkgver=1.0.0
pkgrel=1
pkgdesc="A better screenshot tool for Wayland using grim and GTK"
arch=('x86_64')
url="https://github.com/JustSomeLazyFox/TurboShot"
license=('MIT')
depends=('glibc' 'gtkmm-4.0' 'gtk4-layer-shell')
makedepends=('git')
source=("$pkgname-$pkgver.tar.gz::$url/archive/v$pkgver.tar.gz")
sha256sums=('PUT_SHA256_HERE')

build() {
    cd "$pkgname-$pkgver"
    make
}

package() {
    cd "$pkgname-$pkgver"
    # Install binary to /usr/bin
    install -Dm755 turboshot "$pkgdir/usr/bin/turboshot"
    
    install -Dm644 LICENSE "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
}