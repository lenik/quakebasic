#include "../test_framework.h"

// Code buffer management tests
TEST(code_buffer_init_free) {
    code_buffer_t buffer;
    qb_error_t result = code_buffer_init(&buffer, 64);
    ASSERT(result == QB_OK);
    ASSERT(buffer.data != NULL);
    ASSERT(buffer.capacity == 64);
    ASSERT(buffer.size == 0);
    ASSERT(buffer.pc == 0);
    
    code_buffer_free(&buffer);
    ASSERT(buffer.data == NULL);
    ASSERT(buffer.capacity == 0);
    ASSERT(buffer.size == 0);
}

TEST(code_buffer_byte_emission) {
    code_buffer_t buffer;
    code_buffer_init(&buffer, 16);
    
    // Test single byte emission
    qb_error_t result = code_buffer_emit_byte(&buffer, 0x48);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 1);
    ASSERT(buffer.data[0] == 0x48);
    
    // Test multiple bytes
    result = code_buffer_emit_byte(&buffer, 0xC7);
    ASSERT(result == QB_OK);
    result = code_buffer_emit_byte(&buffer, 0xC0);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 3);
    ASSERT(buffer.data[1] == 0xC7);
    ASSERT(buffer.data[2] == 0xC0);
    
    code_buffer_free(&buffer);
}

TEST(code_buffer_word_emission) {
    code_buffer_t buffer;
    code_buffer_init(&buffer, 16);
    
    // Test little endian word emission
    qb_error_t result = code_buffer_emit_word(&buffer, 0x1234, true);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 2);
    ASSERT(buffer.data[0] == 0x34); // Little endian: low byte first
    ASSERT(buffer.data[1] == 0x12); // High byte second
    
    // Test big endian word emission
    code_buffer_init(&buffer, 16);
    result = code_buffer_emit_word(&buffer, 0x1234, false);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 2);
    ASSERT(buffer.data[0] == 0x12); // Big endian: high byte first
    ASSERT(buffer.data[1] == 0x34); // Low byte second
    
    code_buffer_free(&buffer);
}

TEST(code_buffer_dword_emission) {
    code_buffer_t buffer;
    code_buffer_init(&buffer, 16);
    
    // Test little endian dword emission
    qb_error_t result = code_buffer_emit_dword(&buffer, 0x12345678, true);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 4);
    ASSERT(buffer.data[0] == 0x78); // Lowest byte first
    ASSERT(buffer.data[1] == 0x56);
    ASSERT(buffer.data[2] == 0x34);
    ASSERT(buffer.data[3] == 0x12); // Highest byte last
    
    code_buffer_free(&buffer);
}

TEST(code_buffer_qword_emission) {
    code_buffer_t buffer;
    code_buffer_init(&buffer, 16);
    
    // Test little endian qword emission
    qb_error_t result = code_buffer_emit_qword(&buffer, 0x123456789ABCDEF0ULL, true);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 8);
    ASSERT(buffer.data[0] == 0xF0); // Lowest byte first
    ASSERT(buffer.data[1] == 0xDE);
    ASSERT(buffer.data[7] == 0x12); // Highest byte last
    
    code_buffer_free(&buffer);
}

TEST(code_buffer_capacity_expansion) {
    code_buffer_t buffer;
    code_buffer_init(&buffer, 4); // Small initial capacity
    
    // Fill initial capacity
    for (int i = 0; i < 4; i++) {
        qb_error_t result = code_buffer_emit_byte(&buffer, 0x90);
        ASSERT(result == QB_OK);
    }
    ASSERT(buffer.size == 4);
    ASSERT(buffer.capacity == 4);
    
    // Force expansion
    qb_error_t result = code_buffer_emit_byte(&buffer, 0x90);
    ASSERT(result == QB_OK);
    ASSERT(buffer.size == 5);
    ASSERT(buffer.capacity > 4); // Should have expanded
    
    code_buffer_free(&buffer);
}

void run_core_code_buffer_tests(void) {
    run_test_code_buffer_init_free();
    run_test_code_buffer_byte_emission();
    run_test_code_buffer_word_emission();
    run_test_code_buffer_dword_emission();
    run_test_code_buffer_qword_emission();
    run_test_code_buffer_capacity_expansion();
}
