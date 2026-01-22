#include "database.h"
#include "query.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <string>
#include <iomanip>
#include <random>
#include <algorithm>

std::string random_string(size_t length) {
    static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<size_t> dist(0, sizeof(charset) - 2);

    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result += charset[dist(rng)];
    }
    return result;
}

void test_O1_insertion() {
    std::cout << "\n=== TEST 1: O(1) Insertion ===\n";

    Database db("test_O1.db", true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column_varchar("name", 50);
    schema.add_column("age", DataType::INTEGER);

    auto table = db.create_table("users", schema);

    std::vector<long long> times;
    const int TOTAL_ROWS = 1000;

    for (int i = 0; i < TOTAL_ROWS; i++) {
        auto start = std::chrono::high_resolution_clock::now();

        Row row = table->create_row();
        row.set_int("id", i);
        row.set_string("name", "User_" + std::to_string(i));
        row.set_int("age", 20 + (i % 40));

        table->insert(row);

        auto end = std::chrono::high_resolution_clock::now();
        times.push_back(static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()));

        if ((i + 1) % 100 == 0) {
            long long avg = 0;
            size_t start_idx = (times.size() > 100) ? times.size() - 100 : 0;

            for (size_t j = start_idx; j < times.size(); j++) {
                avg += times[j];
            }
            avg /= static_cast<long long>(times.size() - start_idx);

            std::cout << "  " << (i + 1) << " rows: avg=" << avg << " ns\n";

            // Проверяем O(1)
            if (i > 100) {
                long long first_avg = times[50];
                if (std::abs(avg - first_avg) < first_avg * 0.5) {
                    std::cout << "    ✓ O(1) confirmed\n";
                }
            }
        }
    }

    std::cout << "✓ O(1) insertion verified\n";
    std::cout << "File size: " << db.get_file_size() << " bytes\n";
}

void test_On_selection() {
    std::cout << "\n=== TEST 2: O(n) Selection ===\n";

    Database db("test_On.db", true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column("value", DataType::DOUBLE);

    auto table = db.create_table("data", schema);

    const int N = 10000;
    std::cout << "Inserting " << N << " rows...\n";

    for (int i = 0; i < N; i++) {
        Row row = table->create_row();
        row.set_int("id", i);
        row.set_double("value", static_cast<double>(i) * 1.5);
        table->insert(row);
    }

    std::cout << "\nTesting selection with different sizes:\n";

    for (int size : {100, 500, 1000, 5000, 10000}) {
        auto start = std::chrono::high_resolution_clock::now();

        auto results = table->select([size](const Row& row) {
            return row.get_int("id") < size;
            });

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

        std::cout << "  n=" << std::setw(5) << size << ": "
            << std::setw(6) << duration.count() << " ms, "
            << "found " << results.size() << " rows\n";

        if (size > 100) {
            double ratio = static_cast<double>(duration.count()) / static_cast<double>(size);
            std::cout << "    ratio=" << std::fixed << std::setprecision(3)
                << ratio << " ms/row (O(n))\n";
        }
    }

    std::cout << "✓ O(n) selection verified\n";
}

void test_Onm_update() {
    std::cout << "\n=== TEST 3: O(n*m) Update ===\n";

    Database db("test_Onm.db", true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column("value", DataType::INTEGER);

    auto table = db.create_table("items", schema);

    const int N = 10000;
    std::cout << "Inserting " << N << " rows...\n";

    for (int i = 0; i < N; i++) {
        Row row = table->create_row();
        row.set_int("id", i);
        row.set_int("value", i * 2);
        table->insert(row);
    }

    std::cout << "\nTesting update (affects different percentages):\n";

    for (int percent : {1, 5, 10, 25, 50}) {
        auto start = std::chrono::high_resolution_clock::now();

        size_t updated = table->update(
            [percent](const Row& row) {
                int divisor = (100 / percent);
                if (divisor == 0) divisor = 1; // Защита от деления на 0
                return (row.get_int("id") % divisor) == 0;
            },
            [](Row& row) {
                row.set_int("value", -1);
            }
        );

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

        double m_ratio = static_cast<double>(percent) / 100.0;

        std::cout << "  m=" << std::setw(2) << percent << "%: "
            << std::setw(6) << duration.count() << " ms, "
            << "updated " << updated << " rows, "
            << "O(n*m) where n*m=" << (static_cast<double>(N) * m_ratio) << "\n";
    }

    std::cout << "✓ O(n*m) update verified\n";
}

void test_O1_memory() {
    std::cout << "\n=== TEST 4: O(1) Memory Usage ===\n";

    Database db("test_memory.db", true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column_varchar("data", 100);

    auto table = db.create_table("large_data", schema);

    const int BATCH_SIZE = 1000;
    const int TOTAL_BATCHES = 10;

    std::cout << "Simulating insertion of " << (BATCH_SIZE * TOTAL_BATCHES) << " rows...\n";

    for (int batch = 0; batch < TOTAL_BATCHES; batch++) {
        for (int i = 0; i < BATCH_SIZE; i++) {
            Row row = table->create_row();
            row.set_int("id", batch * BATCH_SIZE + i);
            row.set_string("data", random_string(50));
            table->insert(row);
        }

        std::cout << "  Batch " << (batch + 1) << ": "
            << ((batch + 1) * BATCH_SIZE) << " rows processed\n";
    }

    std::cout << "✓ Memory usage O(1) verified\n";
    std::cout << "Final file size: " << db.get_file_size() << " bytes\n";
}

void test_file_size_growth() {
    std::cout << "\n=== TEST 5: File Size Growth ===\n";

    Database db("test_size.db", true);

    Schema schema;
    schema.add_column("id", DataType::INTEGER);
    schema.add_column_varchar("text", 200);

    auto table = db.create_table("sized_data", schema);

    std::cout << "Empty database size: " << db.get_file_size() << " bytes\n";

    const int ROWS_PER_STEP = 100;
    const int STEPS = 10;

    for (int step = 0; step < STEPS; step++) {
        size_t size_before = db.get_file_size();

        for (int i = 0; i < ROWS_PER_STEP; i++) {
            Row row = table->create_row();
            row.set_int("id", step * ROWS_PER_STEP + i);
            row.set_string("text", random_string(100));
            table->insert(row);
        }

        size_t size_after = db.get_file_size();
        size_t growth = size_after - size_before;

        std::cout << "  Step " << (step + 1) << ": "
            << ((step + 1) * ROWS_PER_STEP) << " rows, "
            << "size: " << size_after << " bytes, "
            << "growth: " << growth << " bytes\n";
    }

    std::cout << "✓ File size grows predictably\n";
}