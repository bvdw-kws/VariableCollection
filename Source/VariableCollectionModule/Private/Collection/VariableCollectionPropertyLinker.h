// Copyright (C) 2024 Van de Walle Bastien
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
// http://www.apache.org/licenses/LICENSE-2.0

#pragma once

#include "UObject/Object.h"
#include "Templates/SubclassOf.h"

#include "VariableCollectionPropertyLinker.generated.h"

UCLASS(Abstract, DefaultToInstanced, EditInlineNew)
class UVariableCollectionPropertyLinker : public UObject
{
	GENERATED_BODY()

public:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const { return false; }
	
#if WITH_EDITOR
public:
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif // WITH_EDITOR

public:
	virtual void PostLoad() override;
	virtual void PostDuplicate(bool bDuplicateForPIE) override;

public:
	virtual bool SetFromVariableBinding(const FName& Binding);

protected:
	/** Dropdown entries offered for this linker. */
	virtual TArray<FName> CollectPropertyNames() const;
	/** Dropdown entry matching the current binding. Requires a bound collection and property. */
	virtual FName MakeBindingName() const;

	UPROPERTY(meta=(DeprecatedProperty))
	TSubclassOf<UObject> OwnerCollection_DEPRECATED;
	UPROPERTY()
	TObjectPtr<UObject> OwnerCollectionAsset;
	UPROPERTY()
	TFieldPath<FProperty> Property;

#if WITH_EDITORONLY_DATA
protected:
	UPROPERTY(EditAnywhere, Transient, meta=(GetOptions="GetPropertyNames"), DisplayName="Value")
	FName Variable = NAME_None;
#endif // WITH_EDITORONLY_DATA

private:
	UFUNCTION()
	TArray<FName> GetPropertyNames() const;
	
#if WITH_EDITOR
private:
	void ApplyProperty();
#endif // WITH_EDITOR
};

UENUM()
enum class EVariableCollectionRangeBound : uint8
{
	None,
	Min,
	Max
};

/** Binds to a numeric variable, or to one bound of a float or int range variable. */
UCLASS(Abstract)
class UVariableCollectionNumericPropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
	virtual bool SetFromVariableBinding(const FName& Binding) override;

protected:
	virtual TArray<FName> CollectPropertyNames() const override;
	virtual FName MakeBindingName() const override;

	bool IsBoundToRange() const { return RangeBound != EVariableCollectionRangeBound::None; }
	/** Reads the bound side of the range. False if it cannot be read or is open on that side. */
	bool TryGetRangeBound(double& OutValue) const;

private:
	UPROPERTY()
	EVariableCollectionRangeBound RangeBound = EVariableCollectionRangeBound::None;
};

UCLASS(DisplayName="Float")
class UVariableCollectionFloatPropertyLinker : public UVariableCollectionNumericPropertyLinker
{
	GENERATED_BODY()

public:
	float GetVariableValue(float DefaultValue) const;
};

UCLASS(DisplayName="Bool")
class UVariableCollectionBoolPropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	bool GetVariableValue(bool DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};

UCLASS(DisplayName="Int")
class UVariableCollectionIntPropertyLinker : public UVariableCollectionNumericPropertyLinker
{
	GENERATED_BODY()

public:
	int32 GetVariableValue(int32 DefaultValue) const;
};

UCLASS(DisplayName="Vector")
class UVariableCollectionVectorPropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	FVector GetVariableValue(const FVector& DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};

UCLASS(DisplayName="Rotator")
class UVariableCollectionRotatorPropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	FRotator GetVariableValue(const FRotator& DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};

UCLASS(DisplayName="Float Range")
class UVariableCollectionFloatRangePropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	FFloatRange GetVariableValue(const FFloatRange& DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};

UCLASS(DisplayName="Int Range")
class UVariableCollectionIntRangePropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	FInt32Range GetVariableValue(const FInt32Range& DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};

UCLASS(DisplayName="Curve Float")
class UVariableCollectionCurveFloatPropertyLinker : public UVariableCollectionPropertyLinker
{
	GENERATED_BODY()

public:
	TObjectPtr<UCurveFloat> GetVariableValue(const TObjectPtr<UCurveFloat>& DefaultValue) const;

protected:
	virtual bool IsValidPropertyType(const FProperty* ObjProperty) const override;
};
