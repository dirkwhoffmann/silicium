// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "TiaraTypes.h"
#include "CoreError.h"
#include "MediaError.h"
#include "Snapshot.h"
#include "Texture.h"
#include "Images/RVM/Manifest.h"
#include "PeddleDebuggerTypes.h"
#include "utl/io/IOError.h"
#include <exception>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>

namespace tiara {

/* Describes the RVM a machine is stored in. This is a copy. It does not change
 * when the RVM is written later.
 */
struct RVMInfo {

    std::filesystem::path path;
    retro::vault::Manifest manifest;
};


/* Error handling
 *
 * Functions of this API report failures by throwing exceptions that are
 * derived from class Error:
 *
 *   CoreError  : The request does not match the state of the emulator, e.g.,
 *                an invalid option value or an emulator thread that cannot
 *                carry out the request (see CoreError).
 *   IOError    : A file could not be accessed.
 *   MediaError : A snapshot or cartridge is invalid or not supported, or no
 *                cartridge is attached.
 *
 * Functions that hand a request to the emulator thread asynchronously (the
 * ones with the suffix "Async" and the input events) cannot throw failures
 * that happen on the emulator thread.
 */

namespace peddle { class Guards; }

using peddle::Guard;
using peddle::DasmStyle;
using peddle::DasmNumberFormat;
using peddle::RecordedInstruction;

/** Base class of all APIs
 */
class API {

public:

    class Emulator *emu = nullptr;

    API() { }
    API(Emulator *emu) : emu(emu) { }

    /** @brief  Suspends the emulator thread
     *
     *  The call can be nested: the thread continues once resume() has been
     *  called as often as suspend().
     */
    void suspend();

    /** @brief  Resumes the emulator thread after a call to suspend()
     */
    void resume();

protected:

    bool isUserThread() const;
};

/** Memory Debugger API
 */
struct MemoryDebuggerAPI : API {

    class Memory *mem = nullptr;

    /** @brief  Returns a string of characters for a portion of memory.
     *
     *  Unmapped memory (MemType::NONE) is shown as nothing.
     *
     *  @param  src     The memory type the bytes are read from.
     *  @param  addr    First address to dump.
     *  @param  bytes   Number of bytes to dump.
     */
    string ascDump(MemType src, u16 addr, isize bytes) const;

    /** @brief  Returns a string of numbers for a portion of memory.
     *
     *  hexDump() shows the bytes as hexadecimal numbers, decDump() as decimal
     *  numbers, and memDump() as hexadecimal numbers followed by characters.
     *  Each group of 'sz' bytes forms one number and is followed by a space.
     *  Unmapped memory (MemType::NONE) is shown as '--'.
     *
     *  @param  src     The memory type the bytes are read from.
     *  @param  addr    First address to dump.
     *  @param  bytes   Number of bytes to dump.
     *  @param  sz      Group size in bytes (1, 2, or 4).
     */
    string hexDump(MemType src, u16 addr, isize bytes, isize sz = 1) const;
    string decDump(MemType src, u16 addr, isize bytes, isize sz = 1) const;
    string memDump(MemType src, u16 addr, isize bytes, isize sz = 1) const;
};

/** Memory API
 */
struct MemoryAPI : API {

    class Memory *mem = nullptr;

    /** @brief  Memory debugger
     */
    MemoryDebuggerAPI debugger;

    /** @brief  Returns the component's current configuration.
     */
    const MemConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     */
    const MemInfo &getInfo() const;
    const MemInfo &getCachedInfo() const;

    /** @brief  Draws a heatmap of the memory accesses into a 256 x 256 buffer.
     *
     *  The heatmap is recorded while Opt::MEM_HEATMAP is enabled.
     */
    void drawHeatmap(u32 *buffer, isize width, isize height) const;

    /** @brief Reads a byte from memory
     */
    u8 peek(u16 addr) const;

    /** @brief Writes a byte into memory
     */
    void poke(u16 addr, u8 val);


};

/** Guards API
 */
struct GuardsAPI : public API {

    /// The guard list this API operates on
    GuardType type = GuardType::BREAKPOINT;
    const class peddle::Guards *guards = nullptr;

private:

    void send(Cmd cmd, isize nr, u32 addr, isize ignores, bool wait);

public:

    /** @brief  Returns the number of guards in the guard list.
     */
    isize elements() const;

    /** @brief  Returns information about a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    std::optional<GuardInfo> guardNr(isize nr) const;

    /** @brief  Returns information about a guard.
     *  @param  target  The target of the guard to query
     */
    std::optional<GuardInfo> guardAt(u32 target) const;

    /** @brief  Sets a guard.
     *  @param  target  The observed target. For breakpoints and watchpoints,
     *                  the target is a memory address. For catchpoints, the
     *                  target is a vector number (interrupts or traps).
     *  @param  ignores If a value greater zero is given, the guard has to
     *                  to be hit the specified number of times until program
     *                  execution is paused.
     */
    void setAt(u32 target, isize ignores = 0);
    /// Asynchronous version of setAt(): queues the request and returns at once.
    void setAtAsync(u32 target, isize ignores = 0);

    /** @brief  Relocates a guard.
     *  @param  nr      Number of the guard in the guard list
     *  @param  target  New target
     */
    void moveTo(isize nr, u32 target);
    /// Asynchronous version of moveTo(): queues the request and returns at once.
    void moveToAsync(isize nr, u32 target);

    /** @brief  Deletes a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void remove(isize nr);
    /// Asynchronous version of remove(): queues the request and returns at once.
    void removeAsync(isize nr);

    /** @brief  Deletes a guard.
     *  @param  target  The target of the guard to be deleted.
     */
    void removeAt(u32 target);
    /// Asynchronous version of removeAt(): queues the request and returns at once.
    void removeAtAsync(u32 target);

    /** @brief  Deletes all guards.
     */
    void removeAll();
    /// Asynchronous version of removeAll(): queues the request and returns at once.
    void removeAllAsync();

    /** @brief  Enables a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void enable(isize nr);
    /// Asynchronous version of enable(): queues the request and returns at once.
    void enableAsync(isize nr);

    /** @brief  Enables a guard.
     *  @param  target  The target of the guard to be deleted
     */
    void enableAt(u32 target);
    /// Asynchronous version of enableAt(): queues the request and returns at once.
    void enableAtAsync(u32 target);

    /** @brief  Enables all guards.
     */
    void enableAll();
    /// Asynchronous version of enableAll(): queues the request and returns at once.
    void enableAllAsync();

    /** @brief  Disables a guard.
     *  @param  nr      Number of the guard in the guard list
     */
    void disable(isize nr);
    /// Asynchronous version of disable(): queues the request and returns at once.
    void disableAsync(isize nr);

    /** @brief  Disables a guard.
     *  @param  target  The target of the guard to be deleted
     */
    void disableAt(u32 target);
    /// Asynchronous version of disableAt(): queues the request and returns at once.
    void disableAtAsync(u32 target);

    /** @brief  Disables all guards.
     */
    void disableAll();
    /// Asynchronous version of disableAll(): queues the request and returns at once.
    void disableAllAsync();
    void toggle(isize nr);
    /// Asynchronous version of toggle(): queues the request and returns at once.
    void toggleAsync(isize nr);

};

/** CPU Debugger API
 */
struct CPUDebuggerAPI : API {

    class CPU *cpu = nullptr;

    /** @brief  Returns the number of instructions in the record buffer.
     *
     *  @note   The record buffer is only filled in track mode. To save
     *          computation time, the GUI enables track mode when the CPU
     *          inspector is opened and disables track mode when it is
     *          closed.
     */
    isize loggedInstructions() const;

    /** @brief  Empties the record buffer.
     */
    void clearLog();

    /** @brief  Returns an entry from the record buffer.
     *
     *  @param  nr      Index of the instruction in the record buffer
     */
    RecordedInstruction logEntry(isize nr) const;

    /** @brief  Determines how the disassembler displays numbers.
     *
     *  @param  instrFormat Format for numbers inside instructions
     *  @param  dataFormat  Format for printed data values
     */
    void setNumberFormat(DasmNumberFormat instrFormat, DasmNumberFormat dataFormat);

    /** @brief  Disassembles an instruction.
     *
     *  @param  addr    Address of the instruction to disassemble
     *  @param  fmt     String defining the output format. The directives are
     *                  %p (address), %b (instruction bytes), %i (instruction),
     *                  and %f (flags, recorded instructions only).
     *  @param  len     If given, receives the length of the instruction in bytes.
     *  @return The disassembled text.
     *
     *  @throw  CoreError (CoreError::OPT_INV_ARG) if the format is invalid.
     */
    string disassemble(u16 addr, const string &fmt, isize *len = nullptr) const;

    /** @brief  Disassembles an instruction using a specific output style.
     */
    string disassemble(u16 addr, const string &fmt, const DasmStyle &style, isize *len = nullptr) const;

    /** @brief  Disassembles an instruction in a certain number format.
     *
     *  @param  numbers Number format of all printed numbers. The variant
     *                  without this argument uses the format selected by
     *                  DASM_NUMBERS.
     */
    string disassemble(u16 addr, const string &fmt, DasmNumbers numbers, isize *len = nullptr) const;

    /** @brief  Disassembles an instruction from the record buffer.
     *
     *  @param  nr      Index of the instruction in the record buffer
     *  @param  fmt     String defining the output format (see disassemble())
     *  @param  len     If given, receives the length of the instruction in bytes.
     */
    string disassembleRecorded(isize nr, const string &fmt, isize *len = nullptr) const;

    /** @brief  Disassembles a recorded instruction using a specific output style.
     */
    string disassembleRecorded(isize nr, const string &fmt, const DasmStyle &style, isize *len = nullptr) const;

    /** @brief  Disassembles a recorded instruction in a certain number
     *          format.
     */
    string disassembleRecorded(isize nr, const string &fmt, DasmNumbers numbers, isize *len = nullptr) const;
};

/** CPU API
 */
struct CPUAPI : API {

    class CPU *cpu = nullptr;

    /** @brief  CPU debugger
     */
    CPUDebuggerAPI debugger;

    /** @brief  Breakpoints
     */
    GuardsAPI breakpoints;

    /** @brief  Watchpoints
     */
    GuardsAPI watchpoints;

    /** @brief  Returns the component's current state.
     */
    const CPUInfo &getInfo() const;
    const CPUInfo &getCachedInfo() const;
};


/** PIA API
 */
struct PIAAPI : API {

    class PIA *pia = nullptr;

    /** @brief  Returns the component's current configuration.
     */
    const PIAConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     */
    const PIAInfo &getInfo() const;
    const PIAInfo &getCachedInfo() const;

};


/** TIA API
 */
struct TIAAPI : API {

    class TIA *tia = nullptr;

    /** @brief  Provides details about the currently selected TIA chip.
     */
    const TIATraits &getTraits() const;

    /** @brief  Returns the component's current configuration.
     */
    const TIAConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     */
    const TIAInfo &getInfo() const;
    const TIAInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the component.
     */
    const TIAMetrics &getMetrics() const;
    const TIAMetrics &getCachedMetrics() const;

    /** @brief  Returns the RGBA value of a color
     */
    u32 getColor(isize nr) const;

    /** @brief  Returns the RGBA value of a color from a color palette.
     */
    u32 getColor(isize nr, Palette palette) const;

    /** @brief  Write-protects a register.
     */
    void lockReg(TIARegister reg);

    /** @brief  Removes a write-protection from a register.
     */
    void unlockReg(TIARegister reg);

    /** @brief  Toggles the write-protection status of a register.
     */
    void toggleRegLock(TIARegister reg);

    /** @brief  Sets a watchpoint to a register.
     */
    void watchReg(TIARegister reg);

    /** @brief  Removes a watchpoint from a register.
     */
    void unwatchReg(TIARegister reg);

    /** @brief  Toggles the watchpoint status of a register.
     */
    void toggleRegWatch(TIARegister reg);
};


/** Audio Port Public API
 */
struct AudioPortAPI : API {

    class AudioPort *audioPort = nullptr;

    /** @brief  Returns the component's current configuration.
     */
    const AudioPortConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     */
    const AudioPortInfo &getInfo() const;
    const AudioPortInfo &getCachedInfo() const;

    /** @brief  Returns statistical information about the component.
     */
    const AudioPortMetrics &getMetrics() const;
    const AudioPortMetrics &getCachedMetrics() const;


    /// @name Retrieving audio data
    /// @{

    /** @brief  Extracts a number of mono samples from the audio buffer
     *  Internally, the audio port maintains a ringbuffer storing stereo
     *  audio samples. When this function is used, both internal stream are
     *  added together and written to to the destination buffer.
     *  @param  buffer  Pointer to the destination buffer
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyMono(float *buffer, isize n);

    /** @brief  Extracts a number of stereo samples from the audio buffer.
     *  @param  left    Pointer to the left channel's destination buffer.
     *  @param  right   Pointer to the right channel's destination buffer.
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyStereo(float *left, float *right, isize n);

    /** @brief  Extracts a number of stereo samples from the audio buffer.
     *  This function has to be used if a stereo stream is managed in a
     *  single destination buffer. The samples of both channels will be
     *  interleaved, that is, a sample for the left channel will be
     *  followed by a sample of the right channel and vice versa.
     *  @param  buffer  Pointer to the destinationleft buffer.
     *  @param  n       Number of sound samples to copy.
     *  @return         Number of actually copied sound sound samples.
     */
    isize copyInterleaved(float *buffer, isize n);

    /// @}
    /// @name Visualizing waveforms
    /// @{

    /** @brief  Draws the waveform of the left or the right output.
     *  The return value is the highest amplitude. */
    float drawL(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const;
    float drawR(u32 *buffer, isize width, isize height, float maxAmp, u32 color) const;

    /** @brief  Draws a visual representation of the waveform.
     *  The Mac app uses this function to visualize the contents of the
     *  audio buffer in one of it's inspector panels. */
    float draw(u32 *buffer, isize width, isize height,
               float maxAmp, u32 color, isize source = -1) const;
    /// @}

};


/** Video Port Public API
 */
struct VideoPortAPI : API {

    class VideoPort *videoPort = nullptr;

    /** @brief  Returns the component's current configuration.
     */
    const VideoPortConfig &getConfig() const;

    /// @name Retrieving video data
    /// @{

    /** @brief  Returns a pointer to the most recent stable texture
     *
     * The texture dimensions are given by constants tiara::Texture::width
     * and tiara::Texture::height texels. Each texel is represented by a
     * 32 bit color value.
     */
    const u32 *getTexture() const;

    /** @brief  Returns a pointer to the most recent stable X-Ray texture
     *
     * The texture has the same format as the emulator texture. Black texels
     * are not affected by X-Ray.
     */
    const u32 *getXrayTexture() const;

    /// @}

};


/** Shader Settings Public API
 */
struct ShaderSettingsAPI : API {

    class ShaderSettings *shaderSettings = nullptr;

    /** @brief  Returns all shader settings.
     *
     *  The core stores the settings of the shaders the GUI applies to the
     *  emulator texture, but it doesn't interpret them. They are saved in
     *  workspaces, but they are not part of snapshots. Whenever a setting
     *  changes, a SHADER_SETTING message is sent.
     */
    std::map<std::string, std::string> get() const;

    /** @brief  Changes a single setting.
     *
     *  @param  name    A name consisting of letters, digits, '.', and '_'. It
     *                  is converted to upper case.
     *  @param  value   A number or an identifier.
     *  @throw  CoreError if the name or the value is malformed.
     */
    void set(const std::string &name, const std::string &value);

    /** @brief  Replaces all settings.
     *  @throw  CoreError if a name or a value is malformed. In this case, the
     *          settings remain unchanged.
     */
    void set(const std::map<std::string, std::string> &values);

    /** @brief  Removes a single setting.
     */
    void reset(const std::string &name);

    /** @brief  Removes all settings.
     */
    void reset();
};


/** X-Ray Public API
 */
struct XRayAPI : API {

    class XRay *xray = nullptr;

    /** @brief  Returns the component's current configuration.
     */
    const XRayConfig &getConfig() const;
};


/** Logic Analyzer Public API
 */
struct LogicAnalyzerAPI : API {

    class LogicAnalyzer *logicAnalyzer = nullptr;

    /** @brief  Beam traps
     */
    GuardsAPI beamtraps;

    /** @brief  Returns the component's current configuration.
     */
    const LogicAnalyzerConfig &getConfig() const;

    /** @brief  Returns the recorded samples (oldest first).
     *
     *  Samples are recorded while Opt::LA_CONNECT is enabled.
     */
    std::vector<LogicAnalyzerSample> getTrace() const;
};


/** Joystick Public API
 */
struct JoystickAPI : API {

    class Joystick *joystick = nullptr;

    /** @brief  Returns the component's current configuration.
     */
    const JoystickConfig &getConfig() const;

    /** @brief  Returns the component's current state.
     */
    const JoystickInfo &getInfo() const;
    const JoystickInfo &getCachedInfo() const;

    /** @brief  Triggers a gamepad event.
     *
     *  The event is put into the command queue and processed by the emulator
     *  thread.
     */
    void trigger(GamePadAction event);
};


/** Paddle Public API
 */
struct PaddleAPI : API {

    class Paddle *paddle = nullptr;

    /** @brief  Returns the component's current state.
     */
    const PaddleInfo &getInfo() const;
    const PaddleInfo &getCachedInfo() const;

};


/** Control Port API
 */
struct ControlPortAPI : API {

    class ControlPort *controlPort = nullptr;

    /** @brief  Custom API of the joystick connected to this port
     */
    JoystickAPI joystick;

    /** @brief  Custom API of the paddle connected to this port
     */
    PaddleAPI paddle;
};


/** Cartridge Port Public API
 */
struct CartPortAPI : API {

    class CartPort *cartPort = nullptr;

    /// @name Analyzing cartridges
    /// @{

    /** @brief  Returns the traits of the attached cartridge.
     */
    const CartPortInfo &getCartridgeTraits() const;

    /// @}
    /// @name Attaching and detaching cartridges
    /// @{

    /** @brief  Attaches a cartridge.
     *
     *  @param  path    Path to the cartridge image.
     *  @param  reset   Indicates whether the console should be reset.
     */
    void attachCartridge(const std::filesystem::path &path, bool reset = true);

    /** @brief  Asynchronous version of attachCartridge(): queues the request and returns at once.
     *
     *  A failure is not reported. Use the blocking version if the result matters.
     */
    void attachCartridgeAsync(const std::filesystem::path &path, bool reset = true);

    /** @brief  Attaches the built-in test cartridge.
     */
    void attachTestCartridge();

    /** @brief  Removes the attached cartridge.
     */
    void detachCartridge();

    /// @}
};

/** RemoteManager Public API
 */
struct RemoteManagerAPI : public API {

    class RemoteManager *remoteManager = nullptr;

    /// @name Analyzing the emulator
    /// @{

    /** @brief  Returns the component's current state.
     */
    const RemoteManagerInfo &getInfo() const;
    const RemoteManagerInfo &getCachedInfo() const;

    /// @}
};


/** RetroShell Public API
 */
struct RetroShellAPI : API {

    class RetroShell *retroShell = nullptr;

    /// @name Querying the console
    /// @{
    ///
    /** @brief  Returns a copy of the text buffer.
     *  The text buffer contains the complete contents of the console. It
     *  will be expanded when new output is generated. When the buffer
     *  grows too large, old contents is cropped.
     */
    string text() const;

    /** @brief  Returns the relative cursor position.
     *  The returned value is relative to the end of the input line. A value
     *  of 0 indicates that the cursor is at the rightmost position, that
     *  is, one character after the last character of the input line. If the
     *  cursor is at the front of the input line, the value matches the
     *  length of the input line.
     */
    isize cursorRel();

    /// @}
    /// @name Typing characters and strings
    /// @{

    /** @brief  Informs RetroShell that a key has been typed.
     *  @param  key     The pressed key
     *  @param  shift   Status of the shift key
     */
    void press(RSKey key, bool shift = false);

    /** @brief  Informs RetroShell that a key has been typed.
     *  @param  c       The pressed key
     */
    void press(char c);

    /** @brief  Informs RetroShell that multiple keys have been typed.
     *  @param  s       The typed text
     */
    void press(const string &s);

    /// @}
    /// @name Controlling the output stream
    /// @{

    /** @brief  Assign an additional output stream.
     *  In addition to writing the RetroShell output into the text buffer,
     *  RetroShell will write the output into the provides stream.
     */
    void setStream(std::ostream &os);

    /// @}
    /// @name Executing scripts
    /// @{

    /** @brief  Executes a script.
     *  The script is executes asynchroneously. However, RetroShell will
     *  send messages back to the GUI thread to inform about the execution
     *  state. After the last script command has been executed,
     *  MSG\_SCRIPT\_DONE is sent. If shell execution has been aborted due
     *  to an error, MSG\_SCRIPT\_ABORT is sent.
     */
    void execScript(std::stringstream &ss);
    void execScript(const std::ifstream &fs);
    void execScript(const string &contents);

    /// @}
};

/** The user's defaults storage
 *
 *  The defaults storage manages all configuration settings that persist across
 *  multiple application launches. It provides the following functionality:
 *
 *  - **Loading and saving the storage data**
 *
 *    You can persist the user's defaults storage in a file, a stream, or a
 *    string stream.
 *
 *  - **Reading and writing key-value pairs**
 *
 *    The return value is read from the user's defaults storage for registered
 *    keys. For unknown keys, an exception is thrown.
 *
 *  - **Registerung fallback values**
 *
 *    The fallback value is used for registered keys with no custom value set.
 *
 *    @note Setting a fallback value for an unknown key is permitted. In this
 *    case, a new key is registered together with the provided default value.
 *    The GUI utilizes this feature to register additional keys, such as keys
 *    storing shader-relevant parameters that are irrelevant to the emulation
 *    core.
 */
struct DefaultsAPI : API {

    class Defaults *defaults = nullptr;

    DefaultsAPI(Defaults *defaults) : defaults(defaults) { }
    
    ///
    /// @{
    /// @name Loading and saving the key-value storage

public:

    /** @brief  Loads a storage file from disk
     *  @throw  IOError (IOError::FILE_NOT_FOUND)
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(const std::filesystem::path &path);

    /** @brief  Loads a storage file from a stream
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(std::ifstream &stream);

    /** @brief  Loads a storage file from a string stream
     *  @throw  CoreError (CoreError::SYNTAX)
     */
    void load(std::stringstream &stream);

    /** @brief  Saves a storage file to disk
     *  @throw  IOError (IOError::FILE_CANT_WRITE)
     */
    void save(const std::filesystem::path &path);

    /** @brief  Saves a storage file to stream
     */
    void save(std::ofstream &stream);

    /** @brief  Saves a storage file to a string stream
     */
    void save(std::stringstream &stream);


    /// @}
    /// @{
    /// @name Reading key-value pairs

public:

    /** @brief  Queries a key-value pair.
     *  @param  key     The key.
     *  @result The value as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    string getRaw(const string &key) const;

    /** @brief  Queries a key-value pair.
     *  @param  key     The key.
     *  @result The value as an integer. 0 if the value cannot not be parsed.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    i64 get(const string &key) const;

    /** @brief  Queries a key-value pair.
     *  @param  option  A config option whose name is used as the prefix of the key.
     *  @param  nr      Optional number that is appened to the key as suffix.
     *  @result The value as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    i64 get(Opt option, isize nr = 0) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  key     The key.
     *  @result The value as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    string getFallbackRaw(const string &key) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  key     The key.
     *  @result The value as an integer. 0 if the value cannot not be parsed.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    i64 getFallback(const string &key) const;

    /** @brief  Queries a fallback key-value pair.
     *  @param  option  A config option whose name is used as the key.
     *  @param  nr      Optional number that is appened to the key as suffix.
     *  @result The value as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    i64 getFallback(Opt option, isize nr = 0) const;


    /// @}
    /// @{
    /// @name Writing key-value pairs

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  key     The key, given as a string.
     *  @param  value   The value, given as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(const string &key, const string &value);

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as a string.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, const string &value);

    /** @brief  Writes multiple key-value pairs into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value for all pairs, given as a string.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, const string &value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, i64 value);

    /** @brief  Writes multiple key-value pairs into the user storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value for all pairs, given as an integer.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void set(Opt opt, i64 value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  key     The key, given as a string.
     *  @param  value   The value, given as a string.
     */
    void setFallback(const string &key, const string &value);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void setFallback(Opt opt, const string &value);

    /** @brief  Writes multiple key-value pairs into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The shared value for all pairs, given as a string.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     */
    void setFallback(Opt opt, const string &value, std::vector<isize> objids);

    /** @brief  Writes a key-value pair into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The value, given as an integer.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void setFallback(Opt opt, i64 value);

    /** @brief  Writes multiple key-value pairs into the fallback storage.
     *  @param  opt     The option's name forms the prefix of the keys.
     *  @param  value   The shared value for all pairs, given as an integer.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     */
    void setFallback(Opt opt, i64 value, std::vector<isize> objids);


    /// @}
    /// @{
    /// @name Deleting key-value pairs

    /** @brief  Deletes all key-value pairs.
     */
    void remove();

    /** @brief  Deletes a key-value pair
     *  @param  key     The key of the key-value pair.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(const string &key);

    /** @brief  Deletes a key-value pair
     *  @param  option  The option's name forms the key.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(Opt option);

    /** @brief  Deletes multiple key-value pairs.
     *  @param  option  The option's name forms the prefix of the keys.
     *  @param  objids  The keys are parameterized by adding the vector values as suffixes.
     *  @throw  CoreError (CoreError::INVALID_KEY)
     */
    void remove(Opt option, std::vector <isize> objids);

    /// @}
};


/** Atari API
 */
struct AtariAPI : public API {

    class Atari *atari = nullptr;

    /// @name Analyzing the emulator
    /// @{

    /** @brief  Returns the component's current state.
     */
    const AtariInfo &getInfo() const;
    const AtariInfo &getCachedInfo() const;

    /// @}
    /// @name Auto-inspecting components
    /// @{

    /** @brief  Gets the current auto-inspection mask
     *  The GUI utilizes Auto-Inspection to display life updates of the internal
     *  emulator state in the Inspector panel. As soon as an auto-inspection
     *  mask is set, the emulator caches the internal states of the inspected
     *  components at periodic intervals. The inspected components are
     *  specified as a bit mask.
     *
     *  @return A bit mask indicating the components under inspection
     */
    u64 getAutoInspectionMask() const;

    /** @brief  Sets the current auto-inspection mask
     *
     *  For example, the following call enables auto-inspections for the PIA chip
     *  and the CPU: setAutoInspectionMask(1 << Class::PIA | 1 << Class::CPU);
     *
     *  @param  mask A bit mask indicating the components under inspection
     */
    void setAutoInspectionMask(u64 mask);


    /// @}
    /// @name Working with virtual machines
    /// @{

    /** @brief  Describes the RVM the machine is stored in
     *
     *  @return A copy of the RVM's path and manifest, or nothing if the
     *          machine has not been stored in an RVM yet.
     */
    std::optional<RVMInfo> getRVMInfo() const;

    /** @brief  Checks whether an option is part of a workspace
     *
     *  Workspace scripts set these options, and loading a workspace resets
     *  them. The others (e.g., the settings of the host) stay untouched. A
     *  GUI can use this to decide whether a configuration change needs to
     *  be saved.
     */
    bool isWorkspaceOption(Opt opt) const;

    /** @brief  Loads a virtual machine
     *
     *  Opens the RVM, which becomes the machine's RVM, then loads its
     *  workspace. The GUI is told with an RVM_CHANGED message. Nothing
     *  changes if the RVM cannot be opened.
     *
     *  @throw  Error if the RVM cannot be opened.
     */
    void loadVm(const std::filesystem::path &path);

    /** @brief  Saves the machine into a new RVM ("Save As")
     *
     *  Queues the request and returns at once. The new RVM becomes the
     *  machine's RVM. If the path names the current RVM, the workspace is
     *  saved into it. Success and failure are both reported by the HIBERNATED
     *  message.
     */
    void saveVmAsAsync(const std::filesystem::path &path);

    /** @brief  Saves a snapshot, including a screenshot, into the machine's RVM
     *
     *  Queues the request and returns at once. Success and failure are both
     *  reported by the SNAPSHOT_SAVED message.
     */
    void saveSnapshotAsync(utl::Compressor compressor);

    /** @brief  Deletes a snapshot from the machine's RVM
     *
     *  @throw  Error if the machine has no RVM or if the RVM is read-only.
     */
    void removeSnapshot(const utl::UUID &uuid);

    /** @brief  Returns the number of snapshots an RVM keeps by default
     */
    static isize defaultSnapshotLimit();

    /** @brief  Stores a screenshot in the machine's RVM
     *
     *  @param  data        The encoded image (e.g., the bytes of a PNG file)
     *  @param  size        Size of the image in bytes
     *  @param  extension   File extension without the dot (e.g., "png")
     *
     *  @return The UUID of the new screenshot
     *  @throw  Error if the machine has no RVM, or if the RVM is read-only or
     *          cannot be written.
     */
    utl::UUID saveScreenshot(const u8 *data, isize size, const string &extension);

    /** @brief  Deletes a screenshot from the machine's RVM
     *
     *  @throw  Error if the machine has no RVM, or if the RVM is read-only or
     *          cannot be written.
     */
    void removeScreenshot(const utl::UUID &uuid);


    /// @}
    /// @name Handling snapshots
    /// @{

    /** @brief  Takes a snapshot
     *
     *  @param  compressor  The compression method to apply.
     */
    std::unique_ptr<Snapshot> takeSnapshot(utl::Compressor compressor);

    /** @brief  Loads a snapshot into the emulator.
     *
     *  @throw  Error if the snapshot cannot be loaded.
     */
    void loadSnapshot(const Snapshot &snapshot);

    /** @brief  Loads a snapshot from a file.
     *
     *  @throw  Error if the file cannot be read or loaded.
     */
    void loadSnapshot(const std::filesystem::path &path);

    /** @brief  Asynchronous version of loadSnapshot(): queues the request and returns at once.
     *
     *  On success, Msg::SNAPSHOT_RESTORED is sent. A failure is not reported.
     */
    void loadSnapshotAsync(const std::filesystem::path &path);

    /** @brief  Takes a snapshot and saves it to a file.
     *
     *  @throw  Error if the file cannot be written.
     */
    void saveSnapshot(const std::filesystem::path &path, utl::Compressor compressor) const;

    /// @}
};

/** Public interface of the emulator core
 *
 * All functions have to be called from a user thread, i.e., from any thread
 * except the emulator thread. Requests that change the state are carried out
 * on the emulator thread, in the order in which they arrive:
 *
 *   - Plain name: The function waits until the emulator thread has carried out
 *     the request and passes on failures as exceptions. It throws a CoreError
 *     if the emulator thread has not been launched.
 *   - "Async": The function queues the request and returns at once.
 *
 * Functions that return a piece of the machine state pause the emulator thread
 * for a moment if this is needed to get consistent values.
 */
class Tiara : public API {

    /// Owns the emulator (API::emu points to it)
    std::unique_ptr<class Emulator> owner;

public:

    Tiara();
    ~Tiara();

    Tiara(const Tiara &) = delete;
    Tiara &operator= (const Tiara &) = delete;


    //
    // Static methods
    //

    /// Returns a version string for this release, the snapshot format, or both
    static string version();
    static string snapshotVersion();
    static string build();


    //
    // Launching and halting the emulator thread
    //

    /** @brief  Launches the emulator thread and registers a message listener
     */
    void launch(const void *listener, Callback *func);
    bool isLaunched() const;

    /// Detaches the message listener (no messages are delivered from now on)
    void removeListener();

    /// Terminates the emulator thread
    void halt();

    /// Suspends or resumes the emulator thread. The calls can be nested
    void suspend();
    void resume();


    //
    // Controlling the emulator
    //

    /** @brief  Returns true if the emulator is powered on.
     */
    bool isPoweredOn() const;
    /** @brief  Returns true if the emulator is paused.
     */
    bool isPaused() const;
    /** @brief  Returns true if the emulator is running.
     */
    bool isRunning() const;

    void powerOn();
    /** @brief  Powers the emulator off.
     */
    void powerOff();
    /** @brief  Runs the emulator. It is powered on first if necessary.
     */
    void run();
    void pause();
    void hardReset();
    void softReset();

    void powerOnAsync();
    void powerOffAsync();
    /** @brief  Like run(), but returns at once.
     */
    void runAsync();
    void pauseAsync();
    void hardResetAsync();
    void softResetAsync();

    /// Returns the state of the emulator and its performance figures
    EmulatorInfo getInfo() const;
    EmulatorMetrics getMetrics() const;

    /** Warp mode runs the machine as fast as possible. It is on as long as it is
     * requested by at least one source (0 ... 6).
     */
    bool isWarping() const;
    void warpOnAsync(isize source = 0);
    void warpOffAsync(isize source = 0);

    /** @brief  Informs the emulator thread about the next vertical sync of the display
     */
    void wakeUp();


    //
    // Configuring
    //

    i64 get(Opt opt, isize objid = 0) const;
    void set(Opt opt, i64 value);
    void set(Opt opt, i64 value, isize objid);
    void set(MonitorPreset monitor);
    void set(ProfilePreset profile);

    /// Returns the options which are set by a preset
    static OptionList presetOptions(MonitorPreset monitor);
    static OptionList presetOptions(ProfilePreset profile);

    /// Returns the value an option has by default
    static i64 getDefault(Opt opt, isize objid = 0);

    /// Throws an exception if an option cannot be set to a value
    void check(Opt opt, i64 value, isize objid = 0) const;

    /** Queues a configuration request. A failure is reported with Msg::CONFIG.
     * Without an object id, all components with this option are configured.
     */
    void setAsync(Opt opt, i64 value);
    void setAsync(Opt opt, i64 value, isize objid);


    //
    // Using the machine
    //

    /// Attaches a cartridge and restarts the console
    void attachCartridge(const std::filesystem::path &path);
    void attachTestCartridge();
    void detachCartridge();
    CartPortInfo getCartridgeInfo() const;

    /// Returns the state of the remote servers
    RemoteManagerInfo getServerInfo() const;

    /// Returns the position of a switch on the front panel, or operates it
    bool getSwitch(PanelSwitch s) const;
    void setSwitchAsync(PanelSwitch s, bool value);

    /// Moves a joystick
    void joystickAsync(isize port, GamePadAction action);

    /** Sets the state of all switches of a joystick at once. The bits 0 to 4
     * stand for up, down, left, right, and fire. A fire button that is already
     * down is not pressed again, so autofire keeps going.
     */
    void joystickStateAsync(isize port, u8 state, u8 previous);

    /** Turns the knob of a paddle (-1.0 = left, 1.0 = right) to a position or by
     * a certain amount, or operates the fire button. Two paddles (nr = 0, 1) are
     * connected to each port.
     */
    void paddleAsync(isize port, isize nr, double position);
    void movePaddleAsync(isize port, isize nr, double delta);
    void paddleButtonAsync(isize port, isize nr, bool pressed);

    /// Presses or releases a key of a keypad
    void keypadAsync(isize port, KeypadKey key, bool pressed);

    /// Takes or restores a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor = Compressor::GZIP);
    void loadSnapshot(const Snapshot &snapshot);

    /// Saves a snapshot to a file, or restores it
    void saveSnapshot(const std::filesystem::path &path, Compressor compressor = Compressor::GZIP);
    void loadSnapshot(const std::filesystem::path &path);


    //
    // Using virtual machine files (RVM)
    //

    /* A machine can be stored in an RVM, together with its snapshots and
     * screenshots. The Async functions report success and failure by
     * Msg::HIBERNATED or Msg::SNAPSHOT_SAVED.
     */

    /// Returns a description of the machine's RVM (if any)
    std::optional<RVMInfo> getRVMInfo() const;

    /** Opens an RVM, which becomes the machine's RVM (Msg::RVM_CHANGED), and
     * loads its workspace. Nothing changes if the RVM cannot be opened.
     */
    void loadVm(const std::filesystem::path &path);

    /// Saves the workspace and/or a snapshot into the machine's RVM
    void hibernate(bool workspace, bool snapshot);
    void hibernateAsync(bool workspace, bool snapshot);

    /// Saves the machine into a new RVM, which becomes the machine's RVM
    void saveVmAs(const std::filesystem::path &path);
    void saveVmAsAsync(const std::filesystem::path &path);

    /// Saves, restores, or deletes a snapshot of the machine's RVM
    void saveSnapshotAsync(Compressor compressor = Compressor::LZ4);
    void loadSnapshotAsync(const utl::UUID &uuid);
    void removeSnapshot(const utl::UUID &uuid);

    /// Sets the number of snapshots an RVM keeps. The oldest ones are deleted
    void setSnapshotLimit(isize limit);


    //
    // Communicating with the process that has launched the app
    //

    /** Sends a JSON-RPC packet. It is dropped if the RPC server is not running.
     * Received packets are reported by Msg::SRV_RECEIVE.
     */
    void sendRpc(const string &packet);


    //
    // Getting pictures
    //

    /** Passes the most recent frame to a function. The texture is valid until
     * the function returns.
     */
    void withTexture(const std::function<void(const Texture &)> &func) const;

    /** Does the same for the X-Ray texture. The host merges it into the picture
     * if Opt::XRAY_COMPOSITOR is set to GPU.
     */
    void withXRayTexture(const std::function<void(const Texture &)> &func) const;

    /** Returns the signals that have been recorded by X-Ray in a line of the
     * previous frame (one entry per color clock cycle). The result is only
     * meaningful if X-Ray is active.
     */
    std::vector<RecordedSignals> getSignals(isize line) const;

    /// Returns the X-Ray channel a register belongs to (if any)
    static std::optional<XRayChannel> getXRayChannel(TIARegister reg);

    /// Returns the samples recorded by the logic analyzer (oldest first)
    std::vector<LogicAnalyzerSample> getLogicTrace() const;

    /// Returns the name of the register or the component an address belongs to
    static string symbolize(u16 addr, bool read);

    /// Returns the properties of the TV standard that is in use
    TIATraits getVideoTraits() const;

    /// Returns one of the 128 TIA colors in the texture format of the host
    u32 getColor(isize nr) const;


    //
    // Sound
    //

    /** Copies audio samples into a buffer of the host. These functions are meant
     * to be called by the audio thread. If there are not enough samples, the
     * rest of the buffer is filled with zeroes. The number of samples that have
     * been available is returned.
     */
    isize copyMono(float *buffer, isize n);
    isize copyStereo(float *left, float *right, isize n);
    isize copyInterleaved(float *buffer, isize n);

    AudioPortMetrics getAudioMetrics() const;

    /** Plots the waveform of the left (channel = 0) or the right (channel = 1)
     * output, or the one of the first (channel = 2) or the second (channel = 3)
     * sound channel of the TIA into a pixel buffer. Returns the highest amplitude, which is meant
     * to be passed in as 'highest' in the next call to scale the picture.
     */
    float drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const;


    //
    // Inspecting
    //

    AtariInfo getAtariInfo() const;
    CPUInfo getCPUInfo() const;
    PIAInfo getPIAInfo() const;
    TIAInfo getTIAInfo() const;

    /// Writes a TIA register and locks it, so that the program can't overwrite it
    void forceRegister(TIARegister reg, u8 value);
    MemInfo getMemInfo() const;

    /// Returns the number of the selected cartridge bank
    isize getBank() const;

    /** Returns a portion of memory. The values are read without side effects. If
     * a memory type is given, the memory is accessed directly. Otherwise, the
     * values are the ones that are seen by the CPU.
     */
    std::vector<u8> readMemory(u16 addr, isize count) const;
    std::vector<u8> readMemory(MemType type, u16 addr, isize count) const;


    //
    // Debugging
    //

    /// Executes a single instruction or cycle (the emulator has to be paused)
    void stepIntoAsync();
    void stepOverAsync();
    void stepCycleAsync();

    /// Runs until the end of the scanline or the frame (the emulator has to be paused)
    void finishLineAsync();
    void finishFrameAsync();

    /// Lets the CPU execute a BRK instruction
    void breakAsync();

    /// Disassembles a number of instructions
    std::vector<DasmLine> disassemble(u16 addr, isize count) const;

    /** Track mode records the executed instructions. It is on as long as it is
     * requested by at least one source (0 ... 6).
     */
    bool isTracking() const;
    void trackOnAsync(isize source = 0);
    void trackOffAsync(isize source = 0);

    /** Auto inspection makes the emulator thread call inspect() periodically,
     * which shows up as an event in slot SLOT_INS. It is on while the mask is
     * nonzero.
     */
    void setAutoInspectionMaskAsync(u64 mask);

    /// Returns the recorded instructions (the oldest one first), or forgets them
    std::vector<DasmLine> getTrace() const;
    void clearTrace();

    /// Returns or modifies the list of breakpoints or watchpoints
    std::vector<GuardInfo> getGuards(GuardType type) const;
    void setGuardAtAsync(GuardType type, u32 addr);
    void moveGuardAsync(GuardType type, isize nr, u32 addr);
    void toggleGuardAsync(GuardType type, isize nr);
    void removeGuardAsync(GuardType type, isize nr);
    void removeAllGuardsAsync(GuardType type);


    //
    // RetroShell
    //

    /** @brief  Queues a script. The returned number identifies the job in messages
     */
    isize execScriptAsync(const std::filesystem::path &path);
    isize execScriptAsync(const string &contents);

    /// Types a special key, a character, or a text
    void pressAsync(RSKey key, bool shift = false);
    void pressAsync(char c);
    void pressAsync(const string &text);

    /// Returns the cursor position relative to the end of the input line
    isize shellCursor() const;

    /// Returns the shell contents, or redirects the output to a stream
    string shellText() const;
    void setShellStream(std::ostream &os);


    //
    // Internals
    //

    /// Executes a function on the emulator thread (used for testing)
    void call(const std::function<void(class Atari &)> &func);


    //
    // Component API (in the style of VirtualC64.h)
    //

    const EmulatorInfo &getCachedInfo() const;

    /** @brief  Returns true iff the emulator if the emulator is powered off.
     */
    bool isPoweredOff() const;

    /** @brief  Returns true iff the emulator has been suspended.
     */
    bool isSuspended() const;

    /** @brief  Returns true iff the emulator has shut down.
     */
    bool isHalted() const;

    /** @brief  Checks if the emulator is runnable.
     *  The function checks if a cartridge is attached. On success, the
     *  function returns. Otherwise, an exception is thrown.
     *
     *  @throw  MediaError (MediaError::CRT_NO_CARTRIDGE)
     */
    void checkReady() const;

    /** @brief  Enables warp mode.
     */
    void warpOn(isize source = 0);

    /** @brief  Disables warp mode.
     */
    void warpOff(isize source = 0);

    /** @brief  Enables track mode.
     */
    void trackOn(isize source = 0);

    /** @brief  Disables track mode.
     */
    void trackOff(isize source = 0);

    void stepCycle();

    /** @brief  Steps a single instruction
     *
     *  If the emulator is paused, calling this functions steps the CPU for
     *  a single instruction. Otherwise, calling this function
     *  has no effect. The CPU debugger utilizes this function to implement single
     *  stepping.
     */
    void stepInto();

    /** @brief  Steps over the current instruction
     *
     *  If the emulator is paused, calling this functions runs the emulator
     *  until the instruction following the current
     *  instruction has been reached. Otherwise, calling this function
     *  has no effect. The CPU debugger utilizes this function to implement single
     *  stepping.
     *
     *  stepOver() acts like stepInto() except for branching instructions.
     *  For instance, if the current instruction is a `JSR` instruction, the
     *  subroutine will be executed in a single chunk.
     *
     *  @note If the current instruction is a branch instruction which never
     *  returns, the emulator will remain in running state. Calling this
     *  function will then be equivalent to a calling run(), with the exception
     *  of a small runtime overhead since the emulator will check after the
     *  each instruction if the program counter has reached it's target
     *  location.
     */
    void stepOver();

    void finishLine();
    void finishFrame();

    /** @brief  Exports the current configuration.
     *
     *  The current configuration is exported in form of a RetroShell script.
     *  Reading in the script at a later point will restore the configuration.
     *
     *  @param path     The file to write to.
     *  @param diff     If true, only options that differ from their default
     *                  values are exported.
     */
    void exportConfig(const std::filesystem::path &path, bool diff = false) const;
    void exportConfig(std::ostream &stream, bool diff = false) const;

    /** @brief  Queues a function for the emulator thread and returns at once.
     *
     *  @param  fn      The function to carry out.
     *  @param  done    If given, called on the emulator thread once the
     *                  function has been carried out, with the exception the
     *                  function threw (or null).
     */
    void callAsync(std::function<void()> fn,
                   std::function<void(std::exception_ptr)> done = nullptr);

    /** @brief  Feeds a command into the command queue and waits until it has
     *          been carried out.
     *
     *  @throw  The exception thrown by the command, or CoreError
     *          (CoreError::NOT_LAUNCHED) if the emulator thread has not been
     *          launched, is halted, is suspended by the calling thread, or if
     *          the function is called from the emulator thread itself. Use
     *          putAsync() in these situations.
     */
    void put(const Command &cmd);
    void put(Cmd type, i64 payload = 0, i64 payload2 = 0) { put(Command(type, payload, payload2)); }
    void put(Cmd type, ConfigCmd payload)  { put(Command(type, payload)); }
    void put(Cmd type, GamePadCmd payload)  { put(Command(type, payload)); }

    /** @brief  Feeds a command into the command queue and returns at once.
     */
    void putAsync(const Command &cmd);
    void putAsync(Cmd type, i64 payload = 0, i64 payload2 = 0) { putAsync(Command(type, payload, payload2)); }
    void putAsync(Cmd type, ConfigCmd payload)  { putAsync(Command(type, payload)); }
    void putAsync(Cmd type, GamePadCmd payload)  { putAsync(Command(type, payload)); }

    /** @brief  Custom APIs of subcomponents
     */
    static DefaultsAPI defaults;
    AtariAPI atari;
    MemoryAPI mem;
    CPUAPI cpu;
    PIAAPI pia;
    TIAAPI tia;
    AudioPortAPI audioPort;
    VideoPortAPI videoPort;
    XRayAPI xray;
    LogicAnalyzerAPI logicAnalyzer;
    ControlPortAPI controlPort1, controlPort2;
    CartPortAPI cartPort;
    ShaderSettingsAPI shaderSettings;
    RemoteManagerAPI remoteManager;
    RetroShellAPI retroShell;


    /// @name Danger zone
    /// @{

    /** @brief  Gives access to the internal components
     *
     *  @warning These are advanced interfaces. They return the internal objects
     *  the APIs operate on, bypassing all synchronization the dedicated API
     *  functions provide. Use them only while the emulator is suspended. To
     *  make use of the objects, include the corresponding internal headers.
     *  What they offer is not covered by any compatibility promise.
     *
     *  The getters that take a number throw a CoreError (CoreError::OPT_INV_ARG)
     *  if the number is out of range.
     */
    class Emulator &getEmulator();
    class Atari &getAtari();
    class Memory &getMemory();
    class CPU &getCPU();
    class PIA &getPIA();
    class TIA &getTIA();
    class AudioPort &getAudioPort();
    class VideoPort &getVideoPort();
    class XRay &getXRay();
    class LogicAnalyzer &getLogicAnalyzer();
    class ControlPort &getControlPort(isize nr);
    class Joystick &getJoystick(isize port);
    class Paddle &getPaddle(isize port);
    class CartPort &getCartPort();
    class RemoteManager &getRemoteManager();
    class RetroShell &getRetroShell();
    class Defaults &getDefaults();
    /// @}

private:

    /// Reads from the machine while the emulator thread is suspended
    void inspect(const std::function<void(const class Atari &)> &func) const;
};

}
