#include "Licence.h"
#include <juce_cryptography/juce_cryptography.h>
#include <juce_events/juce_events.h>
#include <thread>
#include <cmath>
extern "C" {
#include "licence/monocypher-ed25519.h"
}

namespace licence {

// Score Design Lab's licence public key (Ed25519). The private half lives only on the licence server.
static const char* kPublicKeyHex = "0ccfcfe70338f0114a24fc652cdce03994b6a3bfe8e733adabfbc66bed2f0af0";

static juce::String serverUrl() {
    if (const char* u = std::getenv("BATUTA_LICENCE_URL")) return u;   // testing only
    return "https://licence.scoredesignlab.com";
}

static juce::File store() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
#if JUCE_MAC
        .getChildFile("Application Support")
#endif
        .getChildFile("Score Design Lab").getChildFile("Batuta").getChildFile("licence.json");
}

juce::String machineId() {
    static const juce::String id = [] {
        auto dev = juce::SystemStats::getUniqueDeviceID();
        if (dev.isEmpty()) dev = juce::SystemStats::getComputerName() + juce::SystemStats::getLogonName();
        return juce::SHA256((dev + "|scoredesignlab-batuta").toUTF8()).toHexString();
    }();
    return id;
}
juce::String machineName() {
    auto n = juce::SystemStats::getComputerName();
    return n.isNotEmpty() ? n.substring(0, 60) : juce::String("Computer");
}

juce::String normaliseKey(const juce::String& typed) {
    juce::String k;
    for (auto c : typed.toUpperCase()) {
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) k += juce::String::charToString(c);
    }
    if (!k.startsWith("BATUTA") || k.length() != 26) return {};
    k = k.substring(6);
    return "BATUTA-" + k.substring(0, 5) + "-" + k.substring(5, 10) + "-" + k.substring(10, 15) + "-" + k.substring(15, 20);
}

static bool b64urlDecode(const juce::String& s, juce::MemoryBlock& out) {
    auto t = s.replaceCharacter('-', '+').replaceCharacter('_', '/');
    while (t.length() % 4 != 0) t += "=";
    juce::MemoryOutputStream mo(out, false);
    return juce::Base64::convertFromBase64(mo, t);
}

static bool verifySigned(const juce::String& token, juce::var& p) {
    const int dot = token.indexOfChar('.');
    if (dot <= 0) return false;
    const auto body = token.substring(0, dot), sigTxt = token.substring(dot + 1);
    juce::MemoryBlock sig, js;
    if (!b64urlDecode(sigTxt, sig) || sig.getSize() != 64 || !b64urlDecode(body, js)) return false;
    juce::MemoryBlock pub; pub.loadFromHexString(kPublicKeyHex);
    if (pub.getSize() != 32) return false;
    const auto msg = body.toStdString();
    if (crypto_ed25519_check((const uint8_t*) sig.getData(), (const uint8_t*) pub.getData(), (const uint8_t*) msg.data(), msg.size()) != 0) return false;
    p = juce::JSON::parse(js.toString());
    return true;
}
bool verifyToken(const juce::String& token, const juce::String& key, const juce::String& machine, juce::var* payloadOut) {
    juce::var p;
    if (!verifySigned(token, p)) return false;
    if (p["p"].toString() != "batuta" || p["k"].toString() != key || p["m"].toString() != machine) return false;
    if (payloadOut) *payloadOut = p;
    return true;
}

static juce::File trialStore() { return store().getSiblingFile("trial.json"); }
static juce::var readStore() { return juce::JSON::parse(store().loadFileAsString()); }
static void writeStore(const juce::var& v) { store().getParentDirectory().createDirectory(); store().replaceWithText(juce::JSON::toString(v)); }

Info current() {
    Info i;
    const auto v = readStore();
    const auto key = v["key"].toString(), token = v["token"].toString();
    juce::var p;
    if (key.isNotEmpty() && verifyToken(token, key, machineId(), &p)) { i.licensed = true; i.key = key; i.email = p["e"].toString(); i.name = p["n"].toString(); }
    return i;
}
bool licensed() { return current().licensed; }

// one JSON POST; status 0 = no connection
static juce::var post(const juce::String& path, const juce::var& body, int& status) {
    status = 0;
    juce::URL url(serverUrl() + path);
    url = url.withPOSTData(juce::JSON::toString(body, true));
    auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
        .withExtraHeaders("Content-Type: application/json").withConnectionTimeoutMs(12000).withStatusCode(&status);
    if (auto in = url.createInputStream(opts)) return juce::JSON::parse(in->readEntireStreamAsString());
    return {};
}

static Result fromError(const juce::var& r, int status) {
    if (status == 0) return Result::offline;
    const auto e = r["error"].toString();
    if (e == "invalid" || e == "bad_request") return Result::invalid;
    if (e == "revoked") return Result::revoked;
    if (e == "limit") return Result::limit;
    return Result::server;
}

static void onMessageThread(std::function<void()> f) { juce::MessageManager::callAsync(std::move(f)); }

void activate(const juce::String& typed, std::function<void(Result, juce::String)> done) {
    const auto key = normaliseKey(typed);
    if (key.isEmpty()) { onMessageThread([done] { done(Result::badKey, {}); }); return; }
    std::thread([key, done] {
        auto* o = new juce::DynamicObject();
        o->setProperty("key", key); o->setProperty("machine", machineId()); o->setProperty("name", machineName());
        int status = 0;
        const auto r = post("/v1/activate", juce::var(o), status);
        Result res = Result::server; juce::String detail;
        if (status == 200 && (bool) r["ok"] && verifyToken(r["token"].toString(), key, machineId())) {
            auto* s = new juce::DynamicObject();
            s->setProperty("key", key); s->setProperty("token", r["token"]); s->setProperty("checked", juce::Time::currentTimeMillis());
            writeStore(juce::var(s));
            res = Result::ok;
        } else {
            res = fromError(r, status);
            if (res == Result::limit) {   // the names of the computers that use it
                juce::StringArray names;
                if (auto* a = r["machines"].getArray()) for (auto& m : *a) names.add(m["name"].toString());
                detail = names.joinIntoString(", ");
            }
        }
        onMessageThread([done, res, detail] { done(res, detail); });
    }).detach();
}

void deactivate(std::function<void(Result)> done) {
    const auto v = readStore();
    const auto key = v["key"].toString();
    if (key.isEmpty()) { onMessageThread([done] { done(Result::ok); }); return; }
    std::thread([key, done] {
        auto* o = new juce::DynamicObject();
        o->setProperty("key", key); o->setProperty("machine", machineId());
        int status = 0;
        const auto r = post("/v1/deactivate", juce::var(o), status);
        const Result res = status == 200 && (bool) r["ok"] ? Result::ok : fromError(r, status);
        if (res == Result::ok || res == Result::invalid) store().deleteFile();   // seat freed (or the key is unknown): forget it here
        onMessageThread([done, res] { done(res); });
    }).detach();
}

Trial trial() {
    Trial t;
    const auto v = juce::JSON::parse(trialStore().loadFileAsString());
    juce::var p;
    if (!verifySigned(v["token"].toString(), p) || p["p"].toString() != "batuta-trial" || p["m"].toString() != machineId()) return t;
    t.started = true;
    const double now = (double) juce::Time::currentTimeMillis() / 1000.0, until = (double) p["u"];
    const double seen = (double) v["seen"];
    if (now + 86400.0 < seen) return t;   // the clock was put back: the trial counts as over
    t.active = now < until;
    t.daysLeft = t.active ? (int) std::ceil((until - now) / 86400.0) : 0;
    if (t.active && now > seen) { auto* o = new juce::DynamicObject(); o->setProperty("token", v["token"]); o->setProperty("seen", now); trialStore().replaceWithText(juce::JSON::toString(juce::var(o))); }
    return t;
}
bool usable() { return licensed() || trial().active; }

void startTrial(std::function<void(Result)> done) {
    std::thread([done] {
        auto* o = new juce::DynamicObject();
        o->setProperty("machine", machineId()); o->setProperty("name", machineName());
        int status = 0;
        const auto r = post("/v1/trial", juce::var(o), status);
        juce::var p;
        Result res = fromError(r, status);
        if (status == 200 && (bool) r["ok"] && verifySigned(r["token"].toString(), p) && p["m"].toString() == machineId()) {
            auto* s = new juce::DynamicObject();
            s->setProperty("token", r["token"]); s->setProperty("seen", (double) juce::Time::currentTimeMillis() / 1000.0);
            store().getParentDirectory().createDirectory(); trialStore().replaceWithText(juce::JSON::toString(juce::var(s)));
            res = (bool) r["expired"] ? Result::revoked : Result::ok;   // this computer had its trial before
        }
        onMessageThread([done, res] { done(res); });
    }).detach();
}

void checkNowAndThen() {
    const auto v = readStore();
    const auto key = v["key"].toString();
    const juce::int64 last = (juce::int64) v["checked"];
    if (key.isEmpty() || juce::Time::currentTimeMillis() - last < (juce::int64) 14 * 24 * 3600 * 1000) return;
    std::thread([key, v] {
        auto* o = new juce::DynamicObject();
        o->setProperty("key", key); o->setProperty("machine", machineId());
        int status = 0;
        const auto r = post("/v1/validate", juce::var(o), status);
        if (status != 200) return;   // offline or the server is busy: try again next start
        const auto e = r["error"].toString();
        if (e == "revoked" || e == "invalid" || e == "not_activated") { store().deleteFile(); return; }
        if ((bool) r["ok"]) { if (auto* d = v.getDynamicObject()) { d->setProperty("checked", juce::Time::currentTimeMillis()); writeStore(v); } }
    }).detach();
}

// 1.85: updates. "1.10" is newer than "1.9"; "dev" never asks.
static bool newer(const juce::String& a, const juce::String& b) {
    auto pa = juce::StringArray::fromTokens(a, ".", ""), pb = juce::StringArray::fromTokens(b, ".", "");
    for (int i = 0; i < juce::jmax(pa.size(), pb.size()); ++i) {
        const int x = i < pa.size() ? pa[i].getIntValue() : 0, y = i < pb.size() ? pb[i].getIntValue() : 0;
        if (x != y) return x > y;
    }
    return false;
}
void checkForUpdate(const juce::String& thisVersion, std::function<void(juce::String, juce::String)> found) {
    if (!thisVersion.containsOnly("0123456789.") || thisVersion.isEmpty()) return;
    const auto f = store().getSiblingFile("updates.json");
    const auto v = juce::JSON::parse(f);
    const juce::int64 last = (juce::int64) v["checked"];
    if (juce::Time::currentTimeMillis() - last < (juce::int64) 3 * 24 * 3600 * 1000) return;
    std::thread([thisVersion, found, f, seen = v["seen"].toString()] {
        int status = 0;
        juce::URL url(serverUrl() + "/v1/latest");
        auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(12000).withStatusCode(&status);
        juce::var r;
        if (auto in = url.createInputStream(opts)) r = juce::JSON::parse(in->readEntireStreamAsString());
        if (status != 200 || !(bool) r["ok"]) return;
        const auto latest = r["version"].toString(), notes = r["notes"].toString();
        auto* o = new juce::DynamicObject(); o->setProperty("checked", juce::Time::currentTimeMillis()); o->setProperty("seen", seen);
        const bool tell = newer(latest, thisVersion) && latest != seen;
        if (tell) o->setProperty("seen", latest);
        f.getParentDirectory().createDirectory(); f.replaceWithText(juce::JSON::toString(juce::var(o)));
        if (tell) juce::MessageManager::callAsync([found, latest, notes] { found(latest, notes); });
    }).detach();
}

}
