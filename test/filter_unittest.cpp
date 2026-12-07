#include "filter.h"
#include "gtest/gtest.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// Independent reference: scatter a full convolution in double precision, then
// select output indices at the decimation rate. Do not emit the trailing FIR tail.
std::vector<double> referenceDecimate(const std::vector<float>& input,
                                     const std::vector<float>& coefficients,
                                     const std::vector<float>& history,
                                     unsigned int decimation)
{
    std::vector<float> stream(history);
    stream.insert(stream.end(), input.begin(), input.end());
    std::vector<double> convolution(stream.size() + coefficients.size() - 1, 0.0);
    for (std::size_t i = 0; i < stream.size(); ++i) {
        for (std::size_t k = 0; k < coefficients.size(); ++k) {
            convolution[i + k] += static_cast<double>(stream[i]) * coefficients[k];
        }
    }

    std::vector<double> result;
    for (std::size_t i = history.size(); i < stream.size(); i += decimation) {
        result.push_back(convolution[i]);
    }
    return result;
}

void expectReference(const std::vector<float>& actual, const std::vector<double>& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < actual.size(); ++i) {
        ASSERT_TRUE(std::isfinite(actual[i])) << "sample " << i;
        // Float accumulation versus a double reference: absolute + relative tolerance.
        EXPECT_NEAR(actual[i], expected[i], 1e-5 + 1e-5 * std::abs(expected[i]))
            << "sample " << i;
    }
}

std::vector<float> signal(std::size_t size)
{
    std::vector<float> result(size);
    for (std::size_t i = 0; i < size; ++i) {
        result[i] = static_cast<float>(std::sin(0.17 * i) + 0.3 * std::cos(0.41 * i));
    }
    return result;
}

TEST(FIRDecimator, OriginalAlignedOverflowMatchesReference)
{
    const auto input = signal(100);
    const std::vector<float> coefficients(13, 0.125f);
    std::vector<float> history(12, 0.0f);
    std::vector<float> output;

    convolveBlockFastFIR(output, input, coefficients, history, 10, false);

    expectReference(output, referenceDecimate(input, coefficients, std::vector<float>(12), 10));
    EXPECT_EQ(history, std::vector<float>(input.end() - 12, input.end()));
}

TEST(FIRDecimator, EmptyBlockClearsOutputAndPreservesHistory)
{
    const std::vector<float> coefficients{0.25f, 0.5f, 0.25f};
    std::vector<float> history{2.0f, 3.0f};
    std::vector<float> output{42.0f};

    convolveBlockFastFIR(output, {}, coefficients, history, 5, false);

    EXPECT_TRUE(output.empty());
    EXPECT_EQ(history, (std::vector<float>{2.0f, 3.0f}));
}

TEST(FIRDecimator, ShortAlignedBlockRetainsOlderHistory)
{
    const std::vector<float> coefficients{0.125f, -0.25f, 0.5f, 0.25f, -0.125f};
    const std::vector<float> initial{1.0f, 2.0f, 3.0f, 4.0f};
    const std::vector<float> input{5.0f, 6.0f};
    auto history = initial;
    std::vector<float> output;

    convolveBlockFastFIR(output, input, coefficients, history, 2, false);

    expectReference(output, referenceDecimate(input, coefficients, initial, 2));
    EXPECT_EQ(history, (std::vector<float>{3.0f, 4.0f, 5.0f, 6.0f}));
}

TEST(FIRDecimator, ImpulseWithSingleSampleBlocksMatchesCoefficients)
{
    const std::vector<float> coefficients{0.5f, -0.25f, 0.125f, 0.0625f};
    std::vector<float> history(coefficients.size() - 1, 0.0f);
    std::vector<float> actual, block;
    for (int i = 0; i < 8; ++i) {
        convolveBlockFastFIR(block, {i == 0 ? 1.0f : 0.0f}, coefficients, history, 1, false);
        actual.insert(actual.end(), block.begin(), block.end());
    }
    EXPECT_EQ(actual, (std::vector<float>{0.5f, -0.25f, 0.125f, 0.0625f, 0, 0, 0, 0}));
}

TEST(FIRDecimator, AlignedPartitionsPreserveHistoryAndDecimationPhase)
{
    // Includes every decimation factor used by the active receiver's fast FIR.
    for (unsigned int decimation : {1u, 2u, 3u, 5u, 6u, 10u, 17u}) {
        for (std::size_t taps : {1u, 2u, 13u, 151u}) {
            SCOPED_TRACE(::testing::Message() << "decimation=" << decimation << " taps=" << taps);
            std::vector<float> coefficients(taps);
            for (std::size_t k = 0; k < taps; ++k) {
                coefficients[k] = static_cast<float>(static_cast<int>((k * 7) % 19) - 9) / 32.0f;
            }
            const auto input = signal(32 * decimation);
            const auto initial = signal(taps - 1);
            auto history = initial;
            std::vector<float> actual, output;
            std::size_t offset = 0;
            for (unsigned int blocks : {1u, 0u, 2u, 7u, 1u, 3u, 18u, 0u}) {
                const std::size_t count = blocks * decimation;
                const std::vector<float> chunk(input.begin() + offset, input.begin() + offset + count);
                convolveBlockFastFIR(output, chunk, coefficients, history, decimation, false);
                ASSERT_EQ(output.size(), blocks);
                actual.insert(actual.end(), output.begin(), output.end());
                offset += count;
            }
            ASSERT_EQ(offset, input.size());
            expectReference(actual, referenceDecimate(input, coefficients, initial, decimation));

            auto combined = initial;
            combined.insert(combined.end(), input.begin(), input.end());
            EXPECT_EQ(history, std::vector<float>(combined.end() - (taps - 1), combined.end()));

            auto oneBlockHistory = initial;
            convolveBlockFastFIR(output, input, coefficients, oneBlockHistory, decimation, false);
            EXPECT_EQ(actual, output);
            EXPECT_EQ(history, oneBlockHistory);
        }
    }
}

TEST(FIRDecimator, SingleTapNeedsNoHistory)
{
    std::vector<float> history, output;
    convolveBlockFastFIR(output, {1, 2, 3, 4, 5, 6}, {2.0f}, history, 3, false);
    EXPECT_EQ(output, (std::vector<float>{2.0f, 8.0f}));
    EXPECT_TRUE(history.empty());
}

TEST(FIRDecimator, InvalidArgumentsLeaveOutputAndHistoryUnchanged)
{
    const std::vector<float> coefficients{0.25f, 0.5f, 0.25f};
    const std::vector<float> savedOutput{42.0f};
    std::vector<float> output = savedOutput;
    std::vector<float> history{2.0f, 3.0f};
    const auto savedHistory = history;

    EXPECT_THROW(convolveBlockFastFIR(output, {1, 2}, coefficients, history, 0, false), std::invalid_argument);
    EXPECT_EQ(output, savedOutput);
    EXPECT_EQ(history, savedHistory);
    EXPECT_THROW(convolveBlockFastFIR(output, {1, 2}, {}, history, 1, false), std::invalid_argument);
    EXPECT_EQ(output, savedOutput);
    EXPECT_EQ(history, savedHistory);

    for (const auto& invalid : {std::vector<float>{}, std::vector<float>{1}, std::vector<float>{1, 2, 3}}) {
        auto wrongHistory = invalid;
        EXPECT_THROW(convolveBlockFastFIR(output, {1, 2}, coefficients, wrongHistory, 1, false), std::invalid_argument);
        EXPECT_EQ(output, savedOutput);
        EXPECT_EQ(wrongHistory, invalid);
    }

    for (const auto& input : {std::vector<float>{1}, std::vector<float>{1, 2, 3}}) {
        EXPECT_THROW(convolveBlockFastFIR(output, input, coefficients, history, 2, false), std::invalid_argument);
        EXPECT_EQ(output, savedOutput);
        EXPECT_EQ(history, savedHistory);
    }
}

TEST(FIRDecimator, AliasingIsRejectedWithoutMutation)
{
    std::vector<float> input{1.0f, 2.0f};
    std::vector<float> coefficients{0.25f, 0.5f, 0.25f};
    std::vector<float> history{2.0f, 3.0f};
    std::vector<float> output{42.0f};
    const auto savedInput = input;
    const auto savedCoefficients = coefficients;
    const auto savedHistory = history;

    EXPECT_THROW(convolveBlockFastFIR(input, input, coefficients, history, 1, false), std::invalid_argument);
    EXPECT_THROW(convolveBlockFastFIR(coefficients, input, coefficients, history, 1, false), std::invalid_argument);
    EXPECT_THROW(convolveBlockFastFIR(history, input, coefficients, history, 1, false), std::invalid_argument);
    EXPECT_THROW(convolveBlockFastFIR(output, input, coefficients, input, 1, false), std::invalid_argument);
    // Input and taps may alias (both are read-only), but taps and history may not.
    const std::vector<float> twoTaps{0.25f, 0.5f};
    EXPECT_THROW(convolveBlockFastFIR(output, input, twoTaps, coefficients, 1, false), std::invalid_argument);
    std::vector<float> oneTap{1.0f};
    EXPECT_THROW(convolveBlockFastFIR(output, {}, oneTap, oneTap, 1, false), std::invalid_argument);

    EXPECT_EQ(input, savedInput);
    EXPECT_EQ(coefficients, savedCoefficients);
    EXPECT_EQ(history, savedHistory);
    EXPECT_EQ(output, (std::vector<float>{42.0f}));
}

template <typename T>
bool readFixtureVector(std::istream& input, const char* expectedLabel, std::vector<T>& values)
{
    std::string label;
    std::size_t count = 0;
    if (!(input >> label >> count) || label != expectedLabel || count > 10000) {
        return false;
    }
    values.resize(count);
    for (auto& value : values) {
        if (!(input >> value)) {
            return false;
        }
    }
    return true;
}

TEST(FIRDecimator, MatchesCheckedInPythonReferenceVectors)
{
    std::ifstream fixture(std::string(SDR_TEST_DATA_DIR) + "/fir_decimator_vectors.txt");
    ASSERT_TRUE(fixture.is_open());
    std::string marker;
    unsigned int caseCount = 0;
    ASSERT_TRUE(static_cast<bool>(fixture >> marker >> caseCount));
    ASSERT_EQ(marker, "SDR_FIR_V1");
    ASSERT_EQ(caseCount, 4u);
    for (unsigned int index = 0; index < caseCount; ++index) {
        std::string name, label;
        unsigned int decimation = 0;
        ASSERT_TRUE(static_cast<bool>(fixture >> marker >> name >> label >> decimation));
        ASSERT_EQ(marker, "case");
        ASSERT_EQ(label, "decimation");
        ASSERT_GT(decimation, 0u);
        SCOPED_TRACE(name);

        std::vector<float> coefficients, history, input, expectedHistory;
        std::vector<std::size_t> blocks;
        std::vector<double> expectedOutput;
        ASSERT_TRUE(readFixtureVector(fixture, "coefficients", coefficients));
        ASSERT_TRUE(readFixtureVector(fixture, "initial_history", history));
        ASSERT_TRUE(readFixtureVector(fixture, "input", input));
        ASSERT_TRUE(readFixtureVector(fixture, "block_lengths", blocks));
        ASSERT_TRUE(readFixtureVector(fixture, "expected_output", expectedOutput));
        ASSERT_TRUE(readFixtureVector(fixture, "final_history", expectedHistory));
        ASSERT_TRUE(static_cast<bool>(fixture >> marker));
        ASSERT_EQ(marker, "end");
        ASSERT_FALSE(coefficients.empty());
        ASSERT_EQ(history.size(), coefficients.size() - 1);

        std::vector<float> actual;
        std::size_t offset = 0;
        for (const auto count : blocks) {
            ASSERT_EQ(count % decimation, 0u);
            ASSERT_LE(count, input.size() - offset);
            const std::vector<float> chunk(input.begin() + offset, input.begin() + offset + count);
            std::vector<float> output{42.0f};
            convolveBlockFastFIR(output, chunk, coefficients, history, decimation, false);
            ASSERT_EQ(output.size(), count / decimation);
            actual.insert(actual.end(), output.begin(), output.end());
            offset += count;
        }
        ASSERT_EQ(offset, input.size());
        expectReference(actual, expectedOutput);
        EXPECT_EQ(history, expectedHistory);
    }
    EXPECT_FALSE(static_cast<bool>(fixture >> marker)) << "Unexpected trailing fixture data";
}

} // namespace
