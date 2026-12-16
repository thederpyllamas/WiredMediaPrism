int ring_buffer_tests();
int package_importer_tests();

int main() {
    if (ring_buffer_tests() != 0) return 1;
    if (package_importer_tests() != 0) return 1;
    return 0;
}
