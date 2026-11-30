// Copyright (C) 2024 Van de Walle Bastien
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// http://www.apache.org/licenses/LICENSE-2.0


#include "VariableCollectionPropertyLinker.h"

#include "Collection/VariableCollection.h"
#include "Curves/CurveFloat.h"
#include "UObject/UnrealType.h"
#include "Utility/Collection/VariableCollectionUtils.h"

//----------------------------------------------------------------------//
// UVariableCollectionPropertyLinker
//----------------------------------------------------------------------//
void UVariableCollectionPropertyLinker::PostLoad()
{
	Super::PostLoad();
	
#if WITH_EDITOR
	if (OwnerCollectionAsset && Property != nullptr)
	{
		Variable = MakeBindingName();
	}
	else if (OwnerCollection_DEPRECATED && Property != nullptr)
	{
		Variable = *FString::Printf(TEXT("%s.%s"),
			*VariableCollection::Utils::GetCollectionClassName_DEPRECATED(
				OwnerCollection_DEPRECATED), *Property->GetFName().ToString());
		Variable = *Variable.ToString().Replace(TEXT("BP_"), TEXT("DA_"));

		SetFromVariableBinding(Variable);
		if (OwnerCollectionAsset && Property != nullptr)
		{
			OwnerCollection_DEPRECATED = nullptr;
			Modify();
		}
	}
#endif // WITH_EDITOR
}

void UVariableCollectionPropertyLinker::PostDuplicate(bool bDuplicateForPIE)
{
	UObject::PostDuplicate(bDuplicateForPIE);
	
#if WITH_EDITOR
	if (!bDuplicateForPIE && OwnerCollectionAsset && Property != nullptr)
	{
		Variable = MakeBindingName();
	}
#endif // WITH_EDITOR
}

#if WITH_EDITOR
void UVariableCollectionPropertyLinker::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetPropertyName() == TEXT("Variable"))
	{
		ApplyProperty();
	}
}

void UVariableCollectionPropertyLinker::ApplyProperty()
{
#if WITH_EDITORONLY_DATA
	SetFromVariableBinding(Variable);
#endif // WITH_EDITORONLY_DATA
}
#endif // WITH_EDITOR

TArray<FName> UVariableCollectionPropertyLinker::GetPropertyNames() const
{
	return CollectPropertyNames();
}

TArray<FName> UVariableCollectionPropertyLinker::CollectPropertyNames() const
{
	return VariableCollection::Utils::GetPropertyNames([this](const FProperty* InProperty)
	{
		return IsValidPropertyType(InProperty);
	});
}

FName UVariableCollectionPropertyLinker::MakeBindingName() const
{
	return *FString::Printf(TEXT("%s.%s"),
		*OwnerCollectionAsset->GetName(), *Property->GetFName().ToString());
}

bool UVariableCollectionPropertyLinker::SetFromVariableBinding(const FName& Binding)
{
	return VariableCollection::Utils::GetVariableCollectionProperty(Binding, OwnerCollectionAsset, Property,
		[this](const FProperty* InProperty)
	{
		return IsValidPropertyType(InProperty);
	});
}

//----------------------------------------------------------------------//
// UVariableCollectionNumericPropertyLinker
//----------------------------------------------------------------------//
bool UVariableCollectionNumericPropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	return CastField<FNumericProperty>(ObjProperty) != nullptr;
}

bool UVariableCollectionNumericPropertyLinker::SetFromVariableBinding(const FName& Binding)
{
	FString Name = Binding.ToString();
	EVariableCollectionRangeBound NewBound = EVariableCollectionRangeBound::None;

	// A suffix only counts after "Asset.Property", so variables named Min or Max still bind directly.
	FString Path;
	FString Suffix;
	if (Name.Split(TEXT("."), &Path, &Suffix, ESearchCase::IgnoreCase, ESearchDir::FromEnd)
		&& Path.Contains(TEXT(".")))
	{
		if (Suffix == TEXT("Min"))
		{
			NewBound = EVariableCollectionRangeBound::Min;
			Name = Path;
		}
		else if (Suffix == TEXT("Max"))
		{
			NewBound = EVariableCollectionRangeBound::Max;
			Name = Path;
		}
	}

	const bool bFound = VariableCollection::Utils::GetVariableCollectionProperty(*Name,
		OwnerCollectionAsset, Property, [this, NewBound](const FProperty* InProperty)
	{
		return NewBound == EVariableCollectionRangeBound::None
			? IsValidPropertyType(InProperty)
			: VariableCollection::Utils::IsRangeProperty(InProperty);
	});

	// A failed lookup keeps the previous property, so keep the previous bound with it.
	if (bFound || Binding.IsNone())
	{
		RangeBound = NewBound;
	}
	return bFound;
}

TArray<FName> UVariableCollectionNumericPropertyLinker::CollectPropertyNames() const
{
	return VariableCollection::Utils::GetNumericPropertyNames();
}

FName UVariableCollectionNumericPropertyLinker::MakeBindingName() const
{
	const FName Name = Super::MakeBindingName();
	if (!IsBoundToRange())
	{
		return Name;
	}
	return *FString::Printf(TEXT("%s.%s"), *Name.ToString(),
		RangeBound == EVariableCollectionRangeBound::Min ? TEXT("Min") : TEXT("Max"));
}

template<typename RangeType>
static bool TryGetBoundValue(const RangeType& Range, bool bMin, double& OutValue)
{
	if (bMin ? !Range.HasLowerBound() : !Range.HasUpperBound())
	{
		return false;
	}
	OutValue = bMin ? Range.GetLowerBoundValue() : Range.GetUpperBoundValue();
	return true;
}

bool UVariableCollectionNumericPropertyLinker::TryGetRangeBound(double& OutValue) const
{
	if (!IsBoundToRange() || !OwnerCollectionAsset)
	{
		return false;
	}

	const bool bMin = RangeBound == EVariableCollectionRangeBound::Min;
	if (VariableCollection::Utils::IsFloatRangeProperty(Property.Get()))
	{
		return TryGetBoundValue(*Property->ContainerPtrToValuePtr<FFloatRange>(OwnerCollectionAsset), bMin, OutValue);
	}
	if (VariableCollection::Utils::IsIntRangeProperty(Property.Get()))
	{
		return TryGetBoundValue(*Property->ContainerPtrToValuePtr<FInt32Range>(OwnerCollectionAsset), bMin, OutValue);
	}
	return false;
}

//----------------------------------------------------------------------//
// UVariableCollectionFloatPropertyLinker
//----------------------------------------------------------------------//
float UVariableCollectionFloatPropertyLinker::GetVariableValue(float DefaultValue) const
{
	if (IsBoundToRange())
	{
		double Bound = 0.0;
		return TryGetRangeBound(Bound) ? static_cast<float>(Bound) : DefaultValue;
	}

	if (OwnerCollectionAsset)
	{
		if (const FNumericProperty* FloatProperty = CastField<FNumericProperty>(Property.Get()))
		{
			const void* ValuePtr = FloatProperty->template ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
			return FloatProperty->GetFloatingPointPropertyValue(ValuePtr);
		}
	}
	return DefaultValue;
}

//----------------------------------------------------------------------//
// UVariableCollectionBoolPropertyLinker
//----------------------------------------------------------------------//
bool UVariableCollectionBoolPropertyLinker::GetVariableValue(bool DefaultValue) const
{
	if (OwnerCollectionAsset)
	{
		if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property.Get()))
		{
			const void* ValuePtr = BoolProperty->template ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
			return BoolProperty->GetPropertyValue(ValuePtr);
		}
	}
	return DefaultValue;
}

bool UVariableCollectionBoolPropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(ObjProperty))
	{
		return true;
	}
	return false;
}

//----------------------------------------------------------------------//
// UVariableCollectionIntPropertyLinker
//----------------------------------------------------------------------//
int32 UVariableCollectionIntPropertyLinker::GetVariableValue(int32 DefaultValue) const
{
	if (IsBoundToRange())
	{
		double Bound = 0.0;
		return TryGetRangeBound(Bound) ? static_cast<int32>(Bound) : DefaultValue;
	}

	if (OwnerCollectionAsset)
	{
		if (const FNumericProperty* IntProperty = CastField<FNumericProperty>(Property.Get()))
		{
			const void* ValuePtr = IntProperty->template ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
			return IntProperty->GetSignedIntPropertyValue(ValuePtr);
		}
	}
	return DefaultValue;
}

//----------------------------------------------------------------------//
// UVariableCollectionVectorPropertyLinker
//----------------------------------------------------------------------//
FVector UVariableCollectionVectorPropertyLinker::GetVariableValue(const FVector& DefaultValue) const
{
	if (OwnerCollectionAsset)
	{
		if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property.Get()))
		{		
			if (StructProperty->Struct == TBaseStructure<FVector>::Get())
			{
				const void* ValueAddress = Property->ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
				return *static_cast<FVector const*>(ValueAddress);
			}			
		}
	}
	return DefaultValue;
}

bool UVariableCollectionVectorPropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	if (const FStructProperty* StructProperty = CastField<FStructProperty>(ObjProperty))
	{
		return StructProperty->Struct == TBaseStructure<FVector>::Get();
	}
	return false;
}

//----------------------------------------------------------------------//
// UVariableCollectionRotatorPropertyLinker
//----------------------------------------------------------------------//
FRotator UVariableCollectionRotatorPropertyLinker::GetVariableValue(const FRotator& DefaultValue) const
{
	if (OwnerCollectionAsset)
	{
		if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property.Get()))
		{		
			if (StructProperty->Struct == TBaseStructure<FRotator>::Get())
			{
				const void* ValueAddress = Property->ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
				return *static_cast<FRotator const*>(ValueAddress);
			}			
		}
	}
	return DefaultValue;
}

bool UVariableCollectionRotatorPropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	if (const FStructProperty* StructProperty = CastField<FStructProperty>(ObjProperty))
	{
		return StructProperty->Struct == TBaseStructure<FRotator>::Get();
	}
	return false;
}

//----------------------------------------------------------------------//
// UVariableCollectionFloatRangePropertyLinker
//----------------------------------------------------------------------//
FFloatRange UVariableCollectionFloatRangePropertyLinker::GetVariableValue(const FFloatRange& DefaultValue) const
{
	if (OwnerCollectionAsset)
	{
		if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property.Get()))
		{
			if (StructProperty->Struct == TBaseStructure<FFloatRange>::Get())
			{
				const void* ValueAddress = Property->ContainerPtrToValuePtr<void>(OwnerCollectionAsset);
				return *static_cast<FFloatRange const*>(ValueAddress);
			}
		}
	}
	return DefaultValue;
}

bool UVariableCollectionFloatRangePropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	if (const FStructProperty* StructProperty = CastField<FStructProperty>(ObjProperty))
	{
		return StructProperty->Struct == TBaseStructure<FFloatRange>::Get();
	}
	return false;
}

//----------------------------------------------------------------------//
// UVariableCollectionIntRangePropertyLinker
//----------------------------------------------------------------------//
FInt32Range UVariableCollectionIntRangePropertyLinker::GetVariableValue(const FInt32Range& DefaultValue) const
{
	if (OwnerCollectionAsset && IsValidPropertyType(Property.Get()))
	{
		return *Property->ContainerPtrToValuePtr<FInt32Range>(OwnerCollectionAsset);
	}
	return DefaultValue;
}

bool UVariableCollectionIntRangePropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	return VariableCollection::Utils::IsIntRangeProperty(ObjProperty);
}

//----------------------------------------------------------------------//
// UVariableCollectionCurveFloatPropertyLinker
//----------------------------------------------------------------------//
TObjectPtr<UCurveFloat> UVariableCollectionCurveFloatPropertyLinker::GetVariableValue(const TObjectPtr<UCurveFloat>& DefaultValue) const
{
	if (OwnerCollectionAsset)
	{
		if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(Property.Get()))
		{
			if (ObjProp->PropertyClass == UCurveFloat::StaticClass())
			{
				const uint8* ValuePtr = ObjProp->ContainerPtrToValuePtr<uint8>(OwnerCollectionAsset);
				return Cast<UCurveFloat>(ObjProp->GetObjectPropertyValue(ValuePtr));
			}
		}
	}
	return DefaultValue;
}

bool UVariableCollectionCurveFloatPropertyLinker::IsValidPropertyType(const FProperty* ObjProperty) const
{
	if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(ObjProperty))
	{
		return ObjProp && ObjProp->PropertyClass == UCurveFloat::StaticClass();
	}
	return false;
}
