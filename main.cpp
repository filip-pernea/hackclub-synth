#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <map>
#include <vector>
#include <sstream>
#include <cfloat>
#include <iomanip>

constexpr double PI = 3.14159265358979323846;

std::vector<float> recBuffer;
std::map<std::string, double> frequencies;
std::map<std::string, int> durations;

/// ADSR related

struct ADSR {
    double attack = 0.01;
    double decay = 0.15;
    double sustain = 0.4;
    double release = 0.05;
};

double getEnvelope(double timePoint, double noteDuration, ADSR env)
{
    double releaseStart = std::max(0.0, noteDuration - env.release);
    if (timePoint >= releaseStart)
    {
        double releaseProgress = (timePoint - releaseStart) / env.release;
        double initialVolume = env.sustain;
        if (releaseStart < env.attack)
            initialVolume = releaseStart / env.attack;
        else if (releaseStart < env.attack + env.decay)
            initialVolume = 1.0 - (releaseStart - env.attack) / env.decay * (1.0 - env.sustain);
        return std::max(0.0, initialVolume * (1.0 - releaseProgress));
    }
    else if (timePoint < env.attack)
        return timePoint / env.attack;
    else if (timePoint < env.attack + env.decay)
    {
        double decayProgress = (timePoint - env.attack) / env.decay;
        return 1.0 - decayProgress * (1.0 - env.sustain);
    }
    else
        return env.sustain;
}

/// wave related

double sineWave(double timePoint, double frequency)
{
    return std::sin(2.0 * PI * timePoint * frequency);
}

double squareWave(double timePoint, double frequency)
{
    if (std::fmod(timePoint * frequency, 1.0) < 0.5)
        return 1.0;
    else
        return -1.0;
}

double triangleWave(double timePoint, double frequency)
{
    return 4.0 * std::abs(std::fmod(timePoint * frequency + 0.25, 1.0) - 0.5) - 1.0;
}

double sawtoothWave(double timePoint, double frequency)
{
    return 2.0 * std::fmod(timePoint * frequency + 0.5, 1.0) - 1.0;
}

double getWave(double timePoint, double frequency, std::string waveType)
{
    if (waveType == "sine")
        return sineWave(timePoint, frequency);
    if (waveType == "square")
        return squareWave(timePoint, frequency);
    if (waveType == "triangle")
        return triangleWave(timePoint, frequency);
    if (waveType == "sawtooth")
        return sawtoothWave(timePoint, frequency);
    return 0;
}

bool appendToBuffer(std::vector<float> &buffer, std::string input, int duration, ADSR adsr, std::string waveType, size_t sampleRate = 48000, double bpm = 120.0)
{
    double noteDuration = (((60.0 / bpm) * 4.0) / duration);
    std::string note = "";
    std::vector<float> out(noteDuration * sampleRate, 0);

    /// note parser
    for (size_t j = 0; j < input.size(); j++)
    {
        if (input[j] != '+')
        {
            note.push_back(input[j]);
            continue;
        }
        for (size_t i = 0; i < out.size(); i++)
        {
            double timePoint = static_cast<double>(i) / sampleRate;
            double amplitude = getWave(timePoint, frequencies[note], waveType);
            double envelope = getEnvelope(timePoint, noteDuration, adsr);
            float fAmplitude = static_cast<float>(0.3 * amplitude * envelope);
            out[i] += fAmplitude;
        }
        note = "";
    }
    for (size_t i = 0; i < out.size(); i++)
    {
        double timePoint = static_cast<double>(i) / sampleRate;
        double amplitude = getWave(timePoint, frequencies[note], waveType);
        double envelope = getEnvelope(timePoint, noteDuration, adsr);
        float fAmplitude = static_cast<float>(0.3 * amplitude * envelope);
        out[i] += fAmplitude;
    }

    /// append to record buffer
    for (size_t i = 0; i < out.size(); i++)
    {
        buffer.push_back(std::clamp(out[i], -1.0f, 1.0f));
        buffer.push_back(std::clamp(out[i], -1.0f, 1.0f));
    }

    return true;
}

size_t findIndexOfNote(std::vector<std::pair<std::string, double>> *filteredNotes, std::string note)
{
    size_t left = 0, right = filteredNotes->size(), middle = (left + right) / 2;
    double frequency = frequencies[note];
    while (left < right)
    {
        if (frequency == filteredNotes->at(middle).second)
            return middle;
        else if (frequency > filteredNotes->at(middle).second)
            left = middle + 1;
        else
            right = middle;
        middle = (left + right) / 2;
    }

    return filteredNotes->size();
}

bool appendToOuputString(std::vector<std::string> &outStrings, std::vector<std::pair<std::string, double>> *filteredNotes, std::string input, int duration)
{
    std::vector<size_t> indexes;

    /// note parser
    std::string note = "";

    for (size_t j = 0; j < input.size(); j++)
    {
        if (input[j] != '+')
        {
            note.push_back(input[j]);
            continue;
        }

        size_t index = findIndexOfNote(filteredNotes, note);
        indexes.push_back(index);

        note = "";
    }

    size_t index = findIndexOfNote(filteredNotes, note);
    indexes.push_back(index);
    int nChar = 16 / duration * 2;
    for (size_t i = 0; i < outStrings.size(); i++)
    {
        if (std::find(indexes.begin(), indexes.end(), i) != indexes.end())
        {
            outStrings[i].push_back('[');
            if (nChar - 2 > 0)
                outStrings[i].append(nChar - 2, '=');
            if (nChar - 1 > 0)
                outStrings[i].push_back(']');
        }
        else
            outStrings[i].append(nChar, ' ');
    }

    return true;
}

bool cmp(std::pair<std::string, double> a, std::pair<std::string, double> b)
{
    if (a.second != b.second)
        return a.second < b.second;

    bool boolA = a.first.find('#') != std::string::npos;
    bool boolB = a.first.find('#') != std::string::npos;
    if (boolA != boolB)
        return boolA;
    return a.first < b.first;
}

bool unq(std::pair<std::string, double> a, std::pair<std::string, double> b)
{
    if (a.second == b.second)
        return true;
    return false;
}

int main(int argc, char* argv[])
{
    /// read key frequencies and durations
    std::ifstream freqIn ("frequencies.txt");
    std::ifstream durIn ("durations.txt");

    std::string key;
    while (freqIn >> key)
    {
        freqIn >> frequencies[key];
    }
    while (durIn >> key)
    {
        durIn >> durations[key];
    }

    if (argc == 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0))
    {
        std::cout << "Options:\n";
        std::cout << "  -b, --bpm <number>         Tempo in BPM (default: 120.0)\n";
        std::cout << "  -a, --attack  <seconds>    ADSR attack time (default: 0.01, minimum: 0.0001)\n";
        std::cout << "  -d, --decay <seconds>      ADSR decay time (default: 0.15, minimum 0.0001)\n";
        std::cout << "  -s, --sustain <value>      ADSR sustain level (default: 0.4)\n";
        std::cout << "  -r, --release <seconds>    ADSR release time (default: 0.05, minimum 0.0001)\n";
        std::cout << "  -w, --wave <type>          Waveform: sine | sawtooth | square | triangle (default: sine)\n";
        std::cout << "  -i, --in, --input <file>   Read notes from a separate file instead of argument\n";
        std::cout << "  -o, --out, --output <file> Output .wav filepath (default: output.wav)\n";
        std::cout << "  -p, --play <0|1>           Play the audio in a loop\n";
        return 0;
    }
    else if (argc < 2)
    {
        std::cerr << "not enough arguments\n";
        return -1;
    }

    /// project variables
    const size_t sampleRate = 48000;
    double bpm = 120.0;
    ADSR adsr;
    std::string waveType = "sine";
    std::vector<std::string> waveTypes = {"sine", "sawtooth", "square", "triangle"};
    std::string outputFile = "output.wav";
    std::string inputFile = "";
    bool useInput = false;

    std::string highestNote;
    double highestFrequency = 0;
    std::string lowestNote;
    double lowestFrequency = DBL_MAX;

    std::vector<std::pair<std::string, double>> filtered;
    std::vector<std::string> printLines;

    bool playAudio = false;

    /// argument parser
    for (int i = 1; i + 1 < argc; i+= 2)
    {
        try
        {
            std::string key = argv[i];
            std::string value = argv[i + 1];
            if (key == "-b" || key == "--bpm")
                bpm = std::stod(value);
            else if (key == "-a" || key == "--attack")
                adsr.attack = std::max(0.0001, std::stod(value));
            else if (key == "-d" || key == "--decay")
                adsr.decay = std::max(0.0001, std::stod(value));
            else if (key == "-s" || key == "--sustain")
                adsr.sustain = std::min(std::stod(value), 1.0);
            else if (key == "-r" || key == "--release")
                adsr.release = std::max(0.0001, std::stod(value));
            else if (key == "-w" || key == "--wave")
            {
                if (std::find(waveTypes.begin(), waveTypes.end(), value) != waveTypes.end())
                    waveType = value;
            }
            else if (key == "-o" || key == "--out" || key == "--output")
                outputFile = value;
            else if (key == "-i" || key == "--in" || key == "--input")
            {
                inputFile = value;
                useInput = true;
            }
            else if (key == "-p" || key == "--play")
            {
                playAudio = std::stoi(value);
            }
        }
        catch (const std::exception&)
        {
            std::cerr << "invalid flag: \"" << argv[i] << " " << argv[i + 1] << "\"\n";
            return -1;
        }
    }

    /// note variables
    std::string userString;
    std::string note = "";
    bool passedNote = false;
    std::string durationString = "";

    /// detect input mode
    if (!useInput)
        userString = argv[argc - 1];
    else
    {
        std::ifstream inputIn (inputFile);
        if (!inputIn.is_open())
        {
            std::cerr << "error opening file: \"" << inputFile << "\"\n";
            return -1;
        }

        std::stringstream inStream;
        inStream << inputIn.rdbuf();
        userString = inStream.str();
    }

    /// note parser
    for (size_t i = 0; i < userString.size(); i++)
    {
        if ((userString[i] == ' ' || userString[i] == '\n' || userString[i] == '\r') && durationString != "" && passedNote)
        {
            std::string individualNote = "";
            for (size_t j = 0; j < note.size(); j++)
            {
                if (note[j] != '+')
                {
                    individualNote.push_back(note[j]);
                    continue;
                }
                if (frequencies[individualNote] > highestFrequency)
                {
                    highestFrequency = frequencies[individualNote];
                    highestNote = individualNote;
                }
                if (frequencies[individualNote] < lowestFrequency && frequencies[individualNote] != 0)
                {
                    lowestFrequency = frequencies[individualNote];
                    lowestNote = individualNote;
                }
                individualNote = "";
            }
            if (frequencies[individualNote] > highestFrequency)
            {
                highestFrequency = frequencies[individualNote];
                highestNote = individualNote;
            }
            if (frequencies[individualNote] < lowestFrequency && frequencies[individualNote] != 0)
            {
                lowestFrequency = frequencies[individualNote];
                lowestNote = individualNote;
            }

            appendToBuffer(recBuffer, note, durations[durationString], adsr, waveType, sampleRate, bpm);
            passedNote = false;
            note = "";
            durationString = "";
        }
        else if (passedNote)
            durationString.push_back(userString[i]);
        else if (userString[i] == ':')
            passedNote = true;
        else
            note.push_back(userString[i]);
    }
    if (durationString != "" && passedNote)
    {
        std::string individualNote = "";
        for (size_t j = 0; j < note.size(); j++)
        {
            if (note[j] != '+')
            {
                individualNote.push_back(note[j]);
                continue;
            }
            if (frequencies[individualNote] > highestFrequency)
            {
                highestFrequency = frequencies[individualNote];
                highestNote = individualNote;
            }
            if (frequencies[individualNote] < lowestFrequency && frequencies[individualNote] != 0)
            {
                lowestFrequency = frequencies[individualNote];
                lowestNote = individualNote;
            }
            individualNote = "";
        }
        if (frequencies[individualNote] > highestFrequency)
        {
            highestFrequency = frequencies[individualNote];
            highestNote = individualNote;
        }
        if (frequencies[individualNote] < lowestFrequency && frequencies[individualNote] != 0)
        {
            lowestFrequency = frequencies[individualNote];
            lowestNote = individualNote;
        }
        appendToBuffer(recBuffer, note, durations[durationString], adsr, waveType, sampleRate, bpm);
    }

    /// create output file
    ma_encoder_config config = ma_encoder_config_init(ma_encoding_format_wav, ma_format_f32, 2, sampleRate);

    if (outputFile.size() < 4 || outputFile.substr(outputFile.size() - 4) != ".wav")
        outputFile += ".wav";

    ma_encoder encoder;
    if (ma_encoder_init_file(outputFile.c_str(), &config, &encoder))
    {
        std::cerr << "failed to create file: \""<< outputFile << "\"\n";
        return -1;
    }

    ma_uint64 totalFrames = recBuffer.size() / 2;
    ma_uint64 framesWritten = 0;

    ma_result res = ma_encoder_write_pcm_frames(&encoder, recBuffer.data(), totalFrames, &framesWritten);

    ma_encoder_uninit(&encoder);

    if ((res != MA_SUCCESS || framesWritten != totalFrames) && totalFrames != 0)
    {
        std::cerr << "wrote only " << framesWritten << " frames, instead of " << totalFrames << "\n";
        return -1;
    }

    /// filter notes
    for (std::map<std::string, double>::iterator i = frequencies.begin(); i != frequencies.end(); i++)
        if (i->second <= highestFrequency && i->second >= lowestFrequency)
            filtered.push_back(*i);

    std::sort(filtered.begin(), filtered.end(), cmp);
    std::vector<std::pair<std::string, double>>::iterator last = std::unique(filtered.begin(), filtered.end(), unq);
    filtered.erase(last, filtered.end());
    
    for (size_t i = 0; i < filtered.size(); i++)
        printLines.push_back("");

    /// note parser (this time for displaying notes
    note = "";
    durationString = "";
    passedNote = false;

    for (size_t i = 0; i < userString.size(); i++)
    {
        if ((userString[i] == ' ' || userString[i] == '\n' || userString[i] == '\r') && durationString != "" && passedNote)
        {
            appendToOuputString(printLines, &filtered, note, durations[durationString]);
            passedNote = false;
            note = "";
            durationString = "";
        }
        else if (passedNote)
            durationString.push_back(userString[i]);
        else if (userString[i] == ':')
            passedNote = true;
        else
            note.push_back(userString[i]);
    }
    if (durationString != "" && passedNote)
        appendToOuputString(printLines, &filtered, note, durations[durationString]);
    
    /// show the piano roll
    if (printLines.empty() || totalFrames == 0)
    {
        std::cout << "song contains only rest notes or is empty\n";
        return 0;
    }

    std::cout << "\n" << std::fixed << std::setprecision(1) << bpm << std::defaultfloat;
    if (bpm < 100)
        std::cout << " ";
    std::cout << " |";
    for (size_t i = 0; i < printLines[0].size() / 2; i++)
    {
        int mod = i % 4;
        if (mod == 0)
            std::cout << (i / 4) % 4 + 1 << " ";
        else if (mod == 1)
            std::cout << "e ";
        else if (mod == 2)
            std::cout << "& ";
        else if (mod == 3)
            std::cout << "a ";
    }
    std::cout << "|\n";
    for (size_t i = filtered.size(); i > 0; i--)
    {
        std::cout << filtered[i - 1].first;
        if (filtered[i - 1].first.size() == 2)
            std::cout << " ###";
        else
            std::cout << "  #";
        std::cout << "|" << printLines[i - 1] << "|\n";
    }
    if (!playAudio)
        return 0;
    
    ma_engine engine;
    if (ma_engine_init(NULL, &engine) != MA_SUCCESS)
    {
        std::cerr << "failed to initialize audio engine\n";
        return -1;
    }

    ma_uint64 frameCount = recBuffer.size() / 2;
    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(ma_format_f32, 2, frameCount, recBuffer.data(), NULL);

    ma_audio_buffer audioBuffer;
    if (ma_audio_buffer_init(&bufferConfig, &audioBuffer) != MA_SUCCESS)
    {
        std::cerr << "failed to initialize audio buffer\n";
        ma_engine_uninit(&engine);
        return -1;
    }

    ma_sound sound;
    if (ma_sound_init_from_data_source(&engine, &audioBuffer, 0, NULL, &sound) != MA_SUCCESS)
    {
        std::cerr << "failed to initialize sound\n";
        ma_audio_buffer_uninit(&audioBuffer);
        ma_engine_uninit(&engine);
        return -1;
    }

    ma_sound_set_looping(&sound, MA_TRUE);
    ma_sound_start(&sound);

    std::cout << "playing audio, press enter to exit\n";
    std::cin.get();

    ma_sound_uninit(&sound);
    ma_audio_buffer_uninit(&audioBuffer);
    ma_engine_uninit(&engine);

    return 0;
}
