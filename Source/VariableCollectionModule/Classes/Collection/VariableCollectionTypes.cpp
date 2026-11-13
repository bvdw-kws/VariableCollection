// Copyright (C) 2024 Van de Walle Bastien
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// http://www.apache.org/licenses/LICENSE-2.0


#include "VariableCollectionTypes.h"

#include "Collection/VariableCollectionPropertyLinker.h"

template<typename T>
static void SetFromVariableBinding(TObjectPtr<T>& Value, FName Binding)
{
	Value = NewObject<T>();
	if (Value)
	{
		Value->SetFromVariableBinding(Binding);
	}
}

//----------------------------------------------------------------------//
// FVariableFloatProperty
//----------------------------------------------------------------------//
FVariableCollectionFloat::FVariableCollectionFloat(float InDefaultValue)
	: DefaultValue(InDefaultValue)
{
}

float FVariableCollectionFloat::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionFloat::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionFloatPropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableBoolProperty
//----------------------------------------------------------------------//
FVariableCollectionBool::FVariableCollectionBool(bool InDefaultValue)
	: DefaultValue(InDefaultValue)
{
}

bool FVariableCollectionBool::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionBool::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionBoolPropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableIntProperty
//----------------------------------------------------------------------//
FVariableCollectionInt::FVariableCollectionInt(int32 InDefaultValue)
	: DefaultValue(InDefaultValue)
{
}

int32 FVariableCollectionInt::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionInt::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionIntPropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableVectorProperty
//----------------------------------------------------------------------//
FVariableCollectionVector::FVariableCollectionVector(FVector InDefaultValue /*= FVector::ZeroVector*/)
	: DefaultValue(InDefaultValue)
{
}

FVector FVariableCollectionVector::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionVector::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionVectorPropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableRotatorProperty
//----------------------------------------------------------------------//
FVariableCollectionRotator::FVariableCollectionRotator(FRotator InDefaultValue /*= FRotator::ZeroRotator*/)
	: DefaultValue(InDefaultValue)
{
}

FRotator FVariableCollectionRotator::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionRotator::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionRotatorPropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableCollectionFloatRange
//----------------------------------------------------------------------//
FVariableCollectionFloatRange::FVariableCollectionFloatRange(const FFloatRange& InDefaultValue /*= FFloatRange()*/)
	// A default constructed FFloatRange has open bounds, which have no value to read.
	// Replace any missing bound with a closed 0 so the default is always usable.
	: DefaultValue(
		InDefaultValue.HasLowerBound() ? InDefaultValue.GetLowerBoundValue() : 0.0f,
		InDefaultValue.HasUpperBound() ? InDefaultValue.GetUpperBoundValue() : 0.0f)
{
}

FVariableCollectionFloatRange::FVariableCollectionFloatRange(float InMin, float InMax)
	: DefaultValue(InMin, InMax)
{
}

FFloatRange FVariableCollectionFloatRange::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

float FVariableCollectionFloatRange::GetMinValue() const
{
	// GetLowerBoundValue() asserts on an open bound, so fall back to 0.
	const FFloatRange Range = GetValue();
	return Range.HasLowerBound() ? Range.GetLowerBoundValue() : 0.0f;
}

float FVariableCollectionFloatRange::GetMaxValue() const
{
	// GetUpperBoundValue() asserts on an open bound, so fall back to 0.
	const FFloatRange Range = GetValue();
	return Range.HasUpperBound() ? Range.GetUpperBoundValue() : 0.0f;
}

void FVariableCollectionFloatRange::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionFloatRangePropertyLinker>(Value, Binding);
}

//----------------------------------------------------------------------//
// FVariableCurveFloatProperty
//----------------------------------------------------------------------//
FVariableCollectionCurveFloat::FVariableCollectionCurveFloat(TObjectPtr<UCurveFloat> InDefaultValue /*= TObjectPtr<UCurveFloat>::ZeroCurveFloat*/)
	: DefaultValue(InDefaultValue)
{
}

TObjectPtr<UCurveFloat> FVariableCollectionCurveFloat::GetValue() const
{
	if (Value)
	{
		return Value->GetVariableValue(DefaultValue);
	}
	return DefaultValue;
}

void FVariableCollectionCurveFloat::SetFromVariableBinding(FName Binding)
{
	::SetFromVariableBinding<UVariableCollectionCurveFloatPropertyLinker>(Value, Binding);
}
