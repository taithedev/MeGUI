// The account of the person in the Hub and the designer: forms they keep online, what they share, and MeGUI Pro. The server is in marketplace/.
#pragma once
#include "form.h"

namespace mg {

enum { ACCOUNT_FORMS, ACCOUNT_SHARED, ACCOUNT_PRO, ACCOUNT_SETTINGS, ACCOUNT_OWNER };
void account_start();          // looks once whether the person is still signed in, and renews the license
void account_open(int tab);    // the dialog
bool account_dialog(const std::string& mine, const std::string& title, std::string& chosen); // true: open the form chosen
bool account_on();
std::string account_name();
std::string account_token(const std::string& address); // for this server, "" when nobody is signed in there
bool account_owner(const std::string& address);
const std::string& account_badge();                    // "owner", "verified" or ""
float badge(const std::string& kind, float x, float cy, float size); // the mark after a name, only ever from the server. Returns its width
void account_card();           // a line with the face, the name and the badge
bool account_kept(const std::string& mine); // exactly this is in the account
void account_invite(const std::string& who, const std::string& invitation, const std::string& title); // to work together, by the name of an account
std::string account_joining(); // an invitation the person said yes to, once
void account_forget();         // tests: signed out, and no file is read
bool account_answer(const std::string& doing, const Reply& r); // what an answer changes. false: it says that something is wrong

std::string market_address();
std::string market_says(const Reply& r); // what is wrong, in words

} // namespace mg
