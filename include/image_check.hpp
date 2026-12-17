#pragma once
#include "image_verify.hpp"

// cheap sanity check of the app's initial stack pointer and reset vector
bool appVectorsValid();

// full signature check of the app image in flash against the built-in public key
VerifyResult appImageVerify();
