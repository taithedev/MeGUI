// Where MeGUI Pro is sold, what its keys are checked with, and where the marketplace is. The private half of the key is in the database of the marketplace, which makes
// the licenses; /api/key there shows the public one. For a server of your own put its key here. tools/license.mjs makes licenses without a server, with a key of its own.
#pragma once
#define MG_PRO_PUBLIC_KEY "f6f2e995fd4dd163123702f5ef5bf96d3991f90e52333614cb32a79401b828fa"  // 64 hexadecimal digits. "" = no key is ever right
#define MG_PRO_SHOP ""        // the page with the button to buy, such as https://example.com/pro
#define MG_PRO_PRICE "$20 a month"
// the marketplace. Another one can be set under Market, Address
#define MG_MARKET "https://br-bitter-poetry-bn6mi2c8-market.compute.c-10.us-east-2.aws.neon.tech"
