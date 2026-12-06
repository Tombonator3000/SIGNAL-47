#pragma once
#include "S47Kit.h"

namespace S47MidnightForms
{
	enum class EForm { Timecard, Binder, Register };
	S47Kit::FW Ink(const FString& Text, float Size = 21.f);
	S47Kit::FW Note(const FString& Text);
	S47Kit::FW PaperKey(S47Kit::FW Key);
	S47Kit::FW Form(US47UI* UI,EForm Kind,const FString& Title,const FString& Stamp,S47Kit::FW Body,S47Kit::FW Footer,TFunction<void()> Back);
}
