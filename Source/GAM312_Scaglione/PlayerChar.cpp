// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerChar.h"

// Sets default values
APlayerChar::APlayerChar()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//Initial setup of camera component.
	PlayerCamComp = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Cam"));

	//Attaching camera to the character mesh and head bone
	PlayerCamComp->SetupAttachment(GetMesh(), "head");

	//Share rotation with controller
	PlayerCamComp->bUsePawnControlRotation = true;

	ResourcesMap.Add(TEXT("Wood"), 0);
	ResourcesMap.Add(TEXT("Stone"), 0);
	ResourcesMap.Add(TEXT("Berry"), 0);
	BuildingNameArray = { TEXT("Wall"), TEXT("Floor"), TEXT("Ceiling") };
	BuildingArray.Init(0, 3);
}

// Called when the game starts or when spawned
void APlayerChar::BeginPlay()
{
	Super::BeginPlay();

	FTimerHandle StatsTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(StatsTimerHandle, this, &APlayerChar::DecreaseStats, 2.0f, true);

	if (objWidget)
	{
		objWidget->UpdatebuildObj(0.0f);
		objWidget->UpdatematOBJ(0.0f);
	}
	
}

// Called every frame
void APlayerChar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (playerUI)
	{
		float HealthPct = Health / 100.0f;
		float HungerPct = Hunger / 100.0f;
		float StaminaPct = Stamina / 100.0f;

		playerUI->UpdateBars(HealthPct, HungerPct, StaminaPct);
	}
	
	if (isBuilding && spawnedPart)
	{
		FVector StartLocation = PlayerCamComp->GetComponentLocation();
		FVector Direction = PlayerCamComp->GetForwardVector() * 400.0f;
		FVector EndLocation = StartLocation + Direction;
		spawnedPart->SetActorLocation(EndLocation);
	}

}

// Called to bind functionality to input
void APlayerChar::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis("MoveForward", this, &APlayerChar::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &APlayerChar::MoveRight);
	PlayerInputComponent->BindAxis("LookUp", this, &APlayerChar::AddControllerPitchInput);
	PlayerInputComponent->BindAxis("Turn", this, &APlayerChar::AddControllerYawInput);
	PlayerInputComponent->BindAction("JumpEvent", IE_Pressed, this, &APlayerChar::StartJump);
	PlayerInputComponent->BindAction("JumpEvent", IE_Released, this, &APlayerChar::StopJump);

	PlayerInputComponent->BindAction("Interact", IE_Pressed, this, &APlayerChar::FindObject);
	PlayerInputComponent->BindAction("RotPart", IE_Pressed, this, &APlayerChar::RotateBuilding);

}

void APlayerChar::MoveForward(float axisValue)
{
	FVector Direction = FRotationMatrix(Controller->GetControlRotation()).GetScaledAxis(EAxis::X);
	AddMovementInput(Direction, axisValue);
}

void APlayerChar::MoveRight(float axisValue)
{
	FVector Direction = FRotationMatrix(Controller->GetControlRotation()).GetScaledAxis(EAxis::Y);
	AddMovementInput(Direction, axisValue);
}

void APlayerChar::StartJump()
{
	bPressedJump = true;
}

void APlayerChar::StopJump()
{
	bPressedJump = false;
}

void APlayerChar::FindObject()
{
	FHitResult HitResult;
	FVector StartLocation = PlayerCamComp->GetComponentLocation();
	FVector Direction = PlayerCamComp->GetForwardVector() * 800.0f;
	FVector EndLocation = StartLocation + Direction;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bTraceComplex = true;
	QueryParams.bReturnFaceIndex = true;

	if (!isBuilding)
	{
		if (GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, QueryParams))
		{
			AResource_M* HitResource = Cast<AResource_M>(HitResult.GetActor());

			if (Stamina > 5.0f && HitResource)
			{
				if (HitResource)
				{
					FString hitName = HitResource->resourceName;
					int resourceValue = HitResource->resourceAmount;

					HitResource->totalResource = HitResource->totalResource - resourceValue;

					if (HitResource->totalResource >= 0)
					{
						GiveResource(resourceValue, hitName);

						matsCollected = matsCollected + resourceValue;

						objWidget->UpdatematOBJ(matsCollected);

						check(GEngine != nullptr);
						GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("Resource Collected"));

						UGameplayStatics::SpawnDecalAtLocation(GetWorld(), hitDecal, FVector(10.0f, 10.0f, 10.0f), HitResult.Location, FRotator(-90, 0, 0), 2.0f);


						SetStamina(-5.0f);
						
					}
					
					if (HitResource->totalResource <= 0)
					{
						HitResource->Destroy();
						if (GEngine)
						{
							GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, TEXT("Resource Depleted"));
						}
					}
				}

			}
		}
	}

	else
	{
		isBuilding = false;
		
		if (objWidget)
		{
			objectsBuilt = objectsBuilt + 1.0f;
			
			objWidget->UpdatebuildObj(objectsBuilt);
		}

	}
	
}

void APlayerChar::SetHealth(float amount)
{
	Health = Health + amount;

	if (Health > 100.0f) Health = 100.0f;

	if (Health <= 0)
	{
		Health = 0.0f;
		OnPlayerDeath();
	}
}

void APlayerChar::SetHunger(float amount)
{
	Hunger = Hunger + amount;

	if (Hunger > 100.0f) Hunger = 100.0f;
	if (Hunger < 0.0f) Hunger = 0.0f;
}

void APlayerChar::SetStamina(float amount)
{
	Stamina = FMath::Clamp(Stamina + amount, 0.0f, 100.0f);
}

void APlayerChar::DecreaseStats()
{
	if (Hunger > 0)
	{
		SetHunger(-1.0f);
	}

	SetStamina(10.0f);

	if (Hunger <= 0)
	{
		SetHealth(-3.0f);
	}
}

void APlayerChar::GiveResource(int amount, FString resourceType)
{
	int32& CurrentAmount = ResourcesMap.FindOrAdd(resourceType);
	CurrentAmount += amount;
}

int32 APlayerChar::GetResourceAmount(const FString& resourceType) const
{
	if (const int32* FoundAmount = ResourcesMap.Find(resourceType))
	{
		return *FoundAmount;
	}
	return 0;
}

void APlayerChar::UpdateResources(float woodAmount, float stoneAmount, FString buildingObject)
{
	int32 BuildIndex = BuildingNameArray.Find(buildingObject);
	if (woodAmount < 0 || stoneAmount < 0 || !BuildingArray.IsValidIndex(BuildIndex)) return;

	int32 RequiredWood = FMath::RoundToInt(woodAmount);
	int32 RequiredStone = FMath::RoundToInt(stoneAmount);

	int32* WoodPtr = ResourcesMap.Find(TEXT("Wood"));
	int32* StonePtr = ResourcesMap.Find(TEXT("Stone"));

	if (WoodPtr && StonePtr && RequiredWood <= *WoodPtr && RequiredStone <= *StonePtr)
	{
		*WoodPtr -= RequiredWood;
		*StonePtr -= RequiredStone;
		BuildingArray[BuildIndex] += 1;
	}
}

void APlayerChar::SpawnBuilding(int buildingID, bool& isSuccess)
{
	if (BuildingArray.IsValidIndex(buildingID) && BuildingArray[buildingID] >= 1)
	{
		isBuilding = true;

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		FVector StartLocation = PlayerCamComp->GetComponentLocation();
		FVector EndLocation = StartLocation + (PlayerCamComp->GetForwardVector() * 450.0f);
		FRotator myRot(0, 0, 0);

		spawnedPart = GetWorld()->SpawnActor<ABuildingPart>(BuildPartClass, EndLocation, myRot, SpawnParams);

		if (spawnedPart)
		{
			BuildingArray[buildingID]--;
			isSuccess = true;
			
			if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Green, TEXT("Part Spawned!"));
		}
	}
	else
	{
		isSuccess = false;
	}
}

void APlayerChar::RotateBuilding()
{
	if (isBuilding && spawnedPart)
	{
		spawnedPart->AddActorWorldRotation(FRotator(0, 90, 0));
	}
}