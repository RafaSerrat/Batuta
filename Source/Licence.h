#pragma once
// 1.85: the licence. A key (BATUTA-XXXXX-XXXXX-XXXXX-XXXXX) is activated once online on up to 2 computers; the server
// answers with a licence signed with Score Design Lab's key, kept in the user's Application Support folder and checked
// offline at every start (no internet needed after activation). Now and then (every 14 days, when online) Batuta asks
// the server whether the key is still good, so a refunded key stops working; no internet just means no check.
#include <juce_core/juce_core.h>
#include <functional>

namespace licence {

enum class Result { ok, invalid, revoked, limit, offline, server, badKey };

struct Info {
    bool licensed = false;
    juce::String key, email, name;
};

Info current();                         // what's stored and verified on this computer
bool licensed();                        // shortcut: current().licensed
juce::String machineId();               // a hash of this computer's id (the same in the plugin and the app)
juce::String machineName();
juce::String normaliseKey(const juce::String& typed);   // "batuta 7k2qm..." -> "BATUTA-7K2QM-..." or empty if it can't be one

// online calls: run on a background thread; done() is called on the message thread
void activate(const juce::String& key, std::function<void(Result, juce::String detail)> done);
void deactivate(std::function<void(Result)> done);   // frees this computer's seat and forgets the licence here
void checkNowAndThen();                              // at start: the 14-day check, silent
// 1.85: a newer version? At most every 3 days, when online, Batuta asks the server; found() runs on the message thread,
// once per new version (it is remembered), with its number and what's new
void checkForUpdate(const juce::String& thisVersion, std::function<void(juce::String version, juce::String notes)> found);

// 1.85: the 14-day trial. Started once per computer online (the server remembers the computer, so deleting files doesn't
// start a new one); the signed answer is kept here and checked offline, like a licence.
struct Trial { bool started = false, active = false; int daysLeft = 0; };
Trial trial();
bool usable();                                       // licensed, or the trial is running
void startTrial(std::function<void(Result)> done);

// for the tests: a token is valid for this key on this machine with this public key
bool verifyToken(const juce::String& token, const juce::String& key, const juce::String& machine, juce::var* payloadOut = nullptr);

}
