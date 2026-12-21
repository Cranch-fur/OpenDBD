ADBDMenuPlayer::ADBDMenuPlayer()
{
    this->RoleSelected = false;
    this->CharacterIndex = -1;
    this->_handPosition = EItemHandPosition::None;
    this->_equippedItemName = NAME_None;
    this->PrimaryActorTick.bCanEverTick = true;

    this->ItemMesh = this->CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ItemMesh"));
    this->ItemMesh->SetupAttachment(this->Mesh, NAME_None);

    this->OnDestroyed.AddDynamic(this, &ADBDMenuPlayer::WrappedOnDestroyed);
}

void ADBDMenuPlayer::BeginPlay()
{
    Super::BeginPlay();
}

void ADBDMenuPlayer::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ADBDMenuPlayer::BeginDestroySequence_Implementation()
{
    this->SetActorEnableCollision(false);
    this->Destroy(false, true);
}

void ADBDMenuPlayer::WrappedOnDestroyed(AActor* DestroyedActor)
{
    if (this->OnDestroyedNonDynamic.IsBound() == true)
    {
        this->OnDestroyedNonDynamic.Broadcast();
    }
}

void ADBDMenuPlayer::EquipItem(FName itemToEquip)
{
    FName ItemID = itemToEquip;
    UGameInstance* GameInstance = this->GetGameInstance();
    if (GameInstance == nullptr || GameInstance->IsA(UDBDGameInstance::StaticClass()) == false)
    {
        GameInstance = nullptr;
    }

    USkeletalMeshComponent* CurrentItemMesh = this->ItemMesh;
    if (IsValid(CurrentItemMesh) == true && IsValid(GameInstance) == true)
    {
        if (ItemID != this->_equippedItemName)
        {
            this->_equippedItemName = ItemID;
            this->_handPosition = EItemHandPosition::None;

            if (ItemID == LoadoutSlotDefaultValue::LOCKED || ItemID == LoadoutSlotDefaultValue::EMPTY || ItemID == NAME_None)
            {
                CurrentItemMesh->SetSkeletalMesh(nullptr, true);
                return;
            }

            UDBDGameInstance* DBDGameInstance = static_cast<UDBDGameInstance*>(GameInstance);
            FItemData* ItemData = DBDGameInstance->DesignTunables->GetItemData(ItemID, true);

            if (ItemData != nullptr && (ItemData->ItemMesh.IsValid() == true || ItemData->ItemMesh.ToStringReference().IsValid() == true))
            {
                this->_handPosition = ItemData->HandPosition;
                USkeletalMesh* MeshToEquip = Cast<USkeletalMesh>(DBDGameInstance->AssetLoader.SynchronousLoad(ItemData->ItemMesh.ToStringReference()));
                CurrentItemMesh->SetSkeletalMesh(MeshToEquip, true);
            }
            else
            {
                if (ItemData == nullptr)
                {
                    UE_LOG(GameFlow, Error, TEXT("Trying to equip an item [%s] that is not defined in the design tunables."), *ItemID.ToString());

                    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
                    AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("Failure_szni"), TEXT("Invalid item")));
                    FString ItemEquipString = AnalyticsConversion::ToString(*ItemID.ToString());
                    AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("ItemToEquip_szni"), ItemEquipString));
                    UBHVRAnalytics::RecordEvent(TEXT("ADBDMenuPlayer.EquipItem"), AnalyticsAttributes);
                }
                else if (ItemData->ItemMesh.IsValid() == false && ItemData->ItemMesh.ToStringReference().IsValid() == false)
                {
                    UE_LOG(GameFlow, Error, TEXT("Trying to equip an item [%s] that has no mesh."), *ItemID.ToString());

                    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
                    AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("Failure_szni"), TEXT("Invalid mesh")));
                    FString ItemEquipString = AnalyticsConversion::ToString(*ItemID.ToString());
                    AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("ItemToEquip_szni"), ItemEquipString));
                    UBHVRAnalytics::RecordEvent(TEXT("ADBDMenuPlayer.EquipItem"), AnalyticsAttributes);
                }

                CurrentItemMesh->SetSkeletalMesh(nullptr, true);
            }
        }
    }
}

void ADBDMenuPlayer::UpdateCustomizationMesh(TArray<FName> customization, bool isVfxVisible)
{
    UGameInstance* GameInstance = this->GetGameInstance();
    if (GameInstance == nullptr || GameInstance->IsA(UDBDGameInstance::StaticClass()) == false)
    {
        GameInstance = nullptr;
    }

    UCustomizedSkeletalMesh* CustomizedSkeletalMesh = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));
    if (IsValid(GameInstance) == true && IsValid(CustomizedSkeletalMesh) == true)
    {
        UDBDGameInstance* DBDGameInstance = static_cast<UDBDGameInstance*>(GameInstance);
        for (int32 Index = 0; Index < customization.Num(); ++Index)
        {
            FName CustomizationItemID = customization[Index];
            FCustomizationItemData* CustomizationItemData = DBDGameInstance->DesignTunables->GetCustomizationItemData(CustomizationItemID, true);
            if (CustomizationItemData != nullptr)
            {
                CustomizedSkeletalMesh->SwitchMesh(CustomizationItemData->PartCategory, CustomizationItemID, isVfxVisible);
            }
        }
    }
}
