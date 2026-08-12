cmake --build build -j4 && \
sudo picotool load -f build/$1.uf2 && \
sudo picotool reboot