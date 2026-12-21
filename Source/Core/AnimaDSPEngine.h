// Source/Core/AnimaDSPEngine.h (summary of public interface)
class AnimaDSPEngine
{
public:
    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset() noexcept;

    // 0-Latency native path (no allocations, FTZ/DAZ protected)
    void processBlock(float* const* channels, int numChannels, int numSamples,
                      const ParameterSnapshot& params) noexcept;

    // Split path when JUCE Processor wraps Saturation in optional 2x/4x IIR oversampling
    void processPreNonlinear(float* const* channels, int numChannels, int numSamples,
                             const ParameterSnapshot& userParams, ParameterSnapshot& outResolved,
                             float* dryL, float* dryR) noexcept;
    void processNonlinearOnly(float* const* channels, int numChannels, int numSamples,
                              const ParameterSnapshot& resolvedParams) noexcept;
    void processPostNonlinear(float* const* channels, int numChannels, int numSamples,
                              const ParameterSnapshot& resolvedParams,
                              const float* dryL, const float* dryR) noexcept;

    static constexpr int getNativeLatencySamples() noexcept { return 0; }
    CharacterEngine& getCharacterEngine() noexcept;
    VocalDNAAnalyzer& getVocalDNA() noexcept;
    MeterSnapshot getMeters() const noexcept;
};
