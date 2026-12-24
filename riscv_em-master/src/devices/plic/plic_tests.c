#include <stdio.h>
#include <string.h>

#include <plic.h>
#include <utilities.h>
#include <unity.h>

plic_td plic = {0};

void setUp(void)
{
    memset(&plic, 0, sizeof(plic_td));
}

void tearDown(void)
{
}

static void plic_write(uint32_t address, uint32_t value)
{
    plic_bus_access(&plic, machine_mode, bus_write_access, address, &value, sizeof(value));
}

static uint32_t plic_read(uint32_t address)
{
    uint32_t value = 0;
    plic_bus_access(&plic, machine_mode, bus_read_access, address, &value, sizeof(value));
    return value;
}

void test_PLIC_read_write_registers(void)
{
    plic_write(0x8, 42);
    TEST_ASSERT_EQUAL_HEX32(0x2, plic_read(0x8));

    plic_write(0x1004, 43);
    TEST_ASSERT_EQUAL_HEX32(43, plic_read(0x1004));

    plic_write(0x2004, 44);
    TEST_ASSERT_EQUAL_HEX32(44, plic_read(0x2004));

    plic_write(0x200000, 45);
    TEST_ASSERT_EQUAL_HEX32(5, plic.priority_threshold);

    plic_write(0x200004, 46);
    TEST_ASSERT_EQUAL_HEX32(46, plic_read(0x200004));
}

void test_PLIC_pending_and_priority(void)
{
    plic.priority[10] = 7;
    plic.enable_bits[0] = (1U << 10);
    plic.priority_threshold = 0;

    TEST_ASSERT_EQUAL_UINT8(0, plic_update(&plic));

    plic.pending_bits[0] |= (1U << 10);
    TEST_ASSERT_EQUAL_UINT8(1, plic_update(&plic));

    plic.priority[12] = 5;
    plic.enable_bits[0] |= (1U << 12);
    plic.pending_bits[0] |= (1U << 12);

    plic.priority[37] = 6;
    plic.enable_bits[1] |= (1U << 5);
    plic.pending_bits[1] |= (1U << 5);

    TEST_ASSERT_EQUAL_UINT8(1, plic_update(&plic));
}

int main(void)
{
    UnityBegin("src/devices/plic/plic_tests.c");
    RUN_TEST(test_PLIC_read_write_registers, __LINE__);
    RUN_TEST(test_PLIC_pending_and_priority, __LINE__);

    return UnityEnd();
}
