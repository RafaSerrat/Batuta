// 1.85: the licence card. Without a licence it's the first thing Batuta shows and it can't be closed; with one, the song
// menu's Licence… opens it to see the key or free this computer for another one.
#include "Editor.h"
#include "Licence.h"

namespace {

class LicenceCard : public Overlay {
public:
    explicit LicenceCard(BatutaEditor& e) : Overlay(e) {
        info = licence::current(); tr = licence::trial();
        card = {340, 180, 600, info.licensed ? 290.0f : 360.0f};
        field.setFont(theme::mono(15.0f));
        field.setJustification(juce::Justification::centred);
        field.setTextToShowWhenEmpty("BATUTA-XXXXX-XXXXX-XXXXX-XXXXX", juce::Colour(0xff6E6259));
        field.setColour(juce::TextEditor::backgroundColourId, juce::Colours::black.withAlpha(0.35f));
        field.setColour(juce::TextEditor::textColourId, juce::Colour(0xffF3EADF));
        field.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xffFAD9BB).withAlpha(0.18f));
        field.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffE8B66B));
        field.onReturnKey = [this] { go(); };
        field.onTextChange = [this] { message = {}; repaint(); };
        if (!info.licensed) addAndMakeVisible(field);
    }
    bool isLicenceCard() const override { return true; }
    void resized() override { field.setBounds(juce::Rectangle<float>(card.getX() + 34, card.getY() + 150, card.getWidth() - 68, 44).toNearestInt()); }
    // without a licence it stays: no closing by clicking outside or by Esc
    void mouseDown(const juce::MouseEvent& e) override {
        for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(e.position)) { auto f = hits[(size_t) i].click; f(e); repaint(); return; }
        if (canClose() && !card.contains(e.position)) close();
    }
    void mouseDrag(const juce::MouseEvent&) override {}
    bool key(const juce::KeyPress& k) override {
        if (k == juce::KeyPress::escapeKey) { if (canClose()) close(); return true; }
        if (k == juce::KeyPress::returnKey && !info.licensed) { go(); return true; }
        return !info.licensed;   // nothing else reaches the page under it while the card is open
    }
    void paint(juce::Graphics& g) override {
        hits.clear();
        if (!canClose()) { g.setColour(juce::Colour(6, 4, 2).withAlpha(0.9f)); g.fillAll(); }
        drawCard(g);
        const float L = card.getX() + 34, W = card.getWidth() - 68;
        if (info.licensed) {
            cardHead(g, "Licence", "Batuta is activated on this computer", "Your licence works on 2 computers. Free this one to use Batuta on another.");
            float y = card.getY() + 104;
            row(g, "Key", info.key, y); y += 34;
            if (info.name.isNotEmpty() || info.email.isNotEmpty()) { row(g, "Licensed to", (info.name.isNotEmpty() ? info.name + "  " : juce::String()) + info.email, y); y += 34; }
            row(g, "This computer", licence::machineName(), y); y += 50;
            const auto free = juce::Rectangle<float>(L, y, 220, 38);
            button(g, free, busy ? juce::String(U8("Freeing\xe2\x80\xa6")) : juce::String("Free this computer"), false);
            if (!busy) hit(free, [this] { freeThis(); }, "Batuta stops working here until you activate it again");
            const auto done = juce::Rectangle<float>(card.getRight() - 34 - 120, y, 120, 38);
            button(g, done, "Done", true); hit(done, [this] { close(); });
        } else {
            // no close button: the card is the way in
            const float T = card.getY();
            // 1.85: three ways in: the trial not started yet, the trial running, the trial over
            const juce::String kick = tr.active ? "BATUTA TRIAL" : tr.started ? "TRIAL ENDED" : "WELCOME TO BATUTA";
            const juce::String title = tr.active ? juce::String(tr.daysLeft) + (tr.daysLeft == 1 ? " day" : " days") + " left in your trial" : tr.started ? juce::String("Your 14-day trial has ended") : juce::String("Activate Batuta");
            const juce::String text = tr.active ? U8("Everything works during the trial. To keep Batuta after it, buy a licence at scoredesignlab.com/batuta and type the key here.")
                                    : tr.started ? U8("Type your licence key to keep using Batuta. You can buy one at scoredesignlab.com/batuta. Your pieces are safe.")
                                    : U8("Type the licence key from your purchase email, or try Batuta free for 14 days. It needs the internet once; after that it works offline. One licence works on 2 computers.");
            g.setColour(juce::Colour(0xffE8B66B)); g.setFont(theme::zetta(7, false, 0.24f)); tDrawText(g, kick, juce::Rectangle<float>(L, T + 22, W, 9), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(theme::ui(20.0f, theme::Weight::Semibold)); tDrawText(g, title, juce::Rectangle<float>(L, T + 34, W, 24), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(theme::ui(12.0f));
            tDrawFittedText(g, text, juce::Rectangle<float>(L, T + 64, W, 50).toNearestInt(), juce::Justification::topLeft, 3);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(theme::ui(11.0f, theme::Weight::Medium)); tDrawText(g, "LICENCE KEY", juce::Rectangle<float>(L, T + 128, W, 14), juce::Justification::centredLeft, true);
            const bool second = tr.active || !tr.started;   // Continue the trial, or start it
            const auto act = juce::Rectangle<float>(L, T + 214, second ? W / 2 - 6 : W, 42);
            button(g, act, busy ? juce::String(U8("Working\xe2\x80\xa6")) : juce::String("Activate"), true);
            if (!busy) hit(act, [this] { go(); });
            if (second) {
                const auto sec = juce::Rectangle<float>(L + W / 2 + 6, T + 214, W / 2 - 6, 42);
                button(g, sec, tr.active ? juce::String("Continue the trial") : juce::String("Try it free for 14 days"), false);
                if (!busy) hit(sec, [this] { if (tr.active) close(); else beginTrial(); }, tr.active ? "Back to Batuta" : "Everything works for 14 days; then it asks for a licence key");
            }
            if (message.isNotEmpty()) {
                g.setColour(messageBad ? juce::Colour(0xffE88A6B) : juce::Colour(0xffB5A79A)); g.setFont(theme::ui(12.0f));
                tDrawFittedText(g, message, juce::Rectangle<float>(L, T + 266, W, 40).toNearestInt(), juce::Justification::topLeft, 3);
            }
            g.setColour(juce::Colour(0xff8A7D72)); g.setFont(theme::ui(11.0f));
            tDrawText(g, U8("Lost your key? Write to support@scoredesignlab.com"), juce::Rectangle<float>(L, card.getBottom() - 34, W, 14), juce::Justification::centredLeft, true);
        }
    }
private:
    licence::Info info;
    licence::Trial tr;
    bool canClose() const { return info.licensed || tr.active; }
    juce::TextEditor field;
    juce::String message; bool messageBad = false, busy = false;

    void row(juce::Graphics& g, const juce::String& label, const juce::String& value, float y) {
        const float L = card.getX() + 34;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(theme::ui(12.0f)); tDrawText(g, label, juce::Rectangle<float>(L, y, 120, 20), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(label == "Key" ? theme::mono(13.0f) : theme::ui(13.0f, theme::Weight::Medium));
        tDrawText(g, value, juce::Rectangle<float>(L + 130, y, card.getWidth() - 68 - 130, 20), juce::Justification::centredLeft, true);
    }
    void button(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool primary) {
        const bool h = hov(r) && !busy;
        g.setColour(primary ? juce::Colour(0xffE8B66B).withAlpha(h ? 1.0f : 0.9f) : juce::Colours::black.withAlpha(h ? 0.4f : 0.25f)); g.fillRoundedRectangle(r, 8);
        if (!primary) { g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), 8, 1); }
        g.setColour(primary ? juce::Colour(0xff1A110B) : juce::Colour(0xffF3EADF)); g.setFont(theme::ui(13.0f, theme::Weight::Semibold));
        tDrawText(g, text, r, juce::Justification::centred, true);
    }
    void say(const juce::String& m, bool bad) { message = m; messageBad = bad; busy = false; repaint(); }
    void go() {
        if (busy) return;
        if (licence::normaliseKey(field.getText()).isEmpty()) { say(U8("That isn't a Batuta key: it starts with BATUTA- and has four groups of five letters and numbers."), true); return; }
        busy = true; message = {}; repaint();
        licence::activate(field.getText(), [sp = juce::Component::SafePointer<LicenceCard>(this)] (licence::Result r, juce::String detail) {
            if (!sp) return;
            using R = licence::Result;
            if (r == R::ok) { sp->busy = false; sp->ed.licenceChanged(); sp->close(); return; }
            if (r == R::invalid) sp->say(U8("We don't know that key. Check it against your purchase email (copy and paste works best)."), true);
            else if (r == R::revoked) sp->say(U8("This key no longer works (it was refunded or cancelled). Write to support@scoredesignlab.com if that's a mistake."), true);
            else if (r == R::limit) sp->say(U8("This key is already used on 2 computers") + (detail.isNotEmpty() ? " (" + detail + ")" : juce::String()) + U8(". Open Batuta on one of them, song menu \xe2\x80\xba Licence\xe2\x80\xa6 \xe2\x80\xba Free this computer, then try again."), true);
            else if (r == R::offline) sp->say(U8("Batuta can't reach the internet. Connect once to activate; after that it works offline."), true);
            else sp->say(U8("Something went wrong on our side. Try again in a minute, or write to support@scoredesignlab.com."), true);
        });
    }
    void beginTrial() {
        busy = true; message = {}; repaint();
        licence::startTrial([sp = juce::Component::SafePointer<LicenceCard>(this)] (licence::Result r) {
            if (!sp) return;
            using R = licence::Result;
            if (r == R::ok) { sp->busy = false; sp->ed.licenceChanged(); sp->close(); return; }
            sp->tr = licence::trial();
            if (r == R::revoked) sp->say(U8("This computer has already had its free trial. Type a licence key to keep using Batuta."), true);
            else if (r == R::offline) sp->say(U8("Batuta can't reach the internet. Connect once to start the trial; after that it works offline."), true);
            else sp->say(U8("Something went wrong on our side. Try again in a minute, or write to support@scoredesignlab.com."), true);
        });
    }
    void freeThis() {
        busy = true; repaint();
        licence::deactivate([sp = juce::Component::SafePointer<LicenceCard>(this)] (licence::Result r) {
            if (!sp) return;
            sp->busy = false;
            if (r == licence::Result::ok || r == licence::Result::invalid) {
                sp->ed.licenceChanged();
                sp->info = licence::current(); sp->card = {340, 170, 600, 360}; sp->addAndMakeVisible(sp->field); sp->resized();
                sp->say(U8("This computer is free. Batuta works again here once you activate it."), false);
            } else if (r == licence::Result::offline) sp->say(U8("Batuta can't reach the internet: connect to free this computer."), true);
            else sp->say(U8("Something went wrong on our side. Try again in a minute."), true);
        });
    }
};

}

std::unique_ptr<Overlay> makeLicenceCard(BatutaEditor& e) { return std::make_unique<LicenceCard>(e); }
