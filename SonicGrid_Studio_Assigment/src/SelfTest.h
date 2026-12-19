// SelfTest - small built-in test suite, run from Help > Run Self-Tests or
// with the command line flag --selftest.
#pragma once
#include <ostream>

namespace SelfTest {
// Writes a PASS/FAIL line per check and returns the number of failures.
int runAll(std::ostream& out);
}
