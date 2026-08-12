cmake --build build -j4 && \
sudo picotool load -f build/acorn.uf2 && \
sudo picotool reboot