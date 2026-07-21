// Fill out your copyright notice in the Description page of Project Settings.

#include "RDGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "RDSaveGame.h"

// Уникальное значение, чтобы среди тысяч чужих лобби на Spacewar (appid 480)
// находить ТОЛЬКО свои. НЕ "123" — это значение из туториалов, его юзают тысячи.
static const FString RD_MatchType = TEXT("RDPROJECT_MP_2026");

URDGameInstance::URDGameInstance()
    : OnCreateSessionCompleteDelegate(FOnCreateSessionCompleteDelegate::CreateUObject(this, &URDGameInstance::OnSessionCreated)),
      OnFindSessionsCompleteDelegate(FOnFindSessionsCompleteDelegate::CreateUObject(this, &URDGameInstance::OnSessionFound)),
      OnJoinSessionCompleteDelegate(FOnJoinSessionCompleteDelegate::CreateUObject(this, &URDGameInstance::OnJoinSession))
{
}

void URDGameInstance::Init()
{
    Super::Init();

    LoadPlayerData();

    IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
    if (!Subsystem)
        return;

    OnlineSessionPtr = Subsystem->GetSessionInterface();
    SessionSearch = MakeShareable(new FOnlineSessionSearch);

    if (Subsystem && GEngine)
    {
        FString Message = FString::Printf(TEXT("SubSystem name: %s"), *Subsystem->GetSubsystemName().ToString());
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Red, Message);
    }
}

void URDGameInstance::CreateSession()
{
    if (OnlineSessionPtr.IsValid())
    {
        FNamedOnlineSession* onlineSession = OnlineSessionPtr->GetNamedSession(NAME_GameSession);
        if (onlineSession != nullptr)
        {
            OnlineSessionPtr->DestroySession(NAME_GameSession);
        }
        CreateSessionCompleteHandle = OnlineSessionPtr->AddOnCreateSessionCompleteDelegate_Handle(OnCreateSessionCompleteDelegate);

        FOnlineSessionSettings SessionSet;
        SessionSet.bAllowJoinInProgress = true;
        SessionSet.bIsLANMatch = false;
        SessionSet.NumPublicConnections = 4;
        SessionSet.bAllowJoinViaPresence = true;
        SessionSet.bUsesPresence = true;
        SessionSet.bShouldAdvertise = true;
        SessionSet.bUseLobbiesIfAvailable = true;
        SessionSet.Set(FName(TEXT("MatchType")), RD_MatchType, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

        ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();
        if (!LocalPlayer || !LocalPlayer->GetPreferredUniqueNetId().IsValid())
            return;

        // ВАЖНО: создаём сессию ОДИН раз (двойной вызов ломал состояние сессии).
        bool bSuccess = OnlineSessionPtr->CreateSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, SessionSet);

        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Green,
                                         FString::Printf(TEXT("CreateSession returned: %s"), bSuccess ? TEXT("TRUE") : TEXT("FALSE")));
    }
}

void URDGameInstance::FindSession()
{
    if (OnlineSessionPtr.IsValid())
    {
        ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();
        OnlineSessionPtr->AddOnFindSessionsCompleteDelegate_Handle(OnFindSessionsCompleteDelegate);

        SessionSearch->bIsLanQuery = false;
        SessionSearch->MaxSearchResults = 500;
        SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
        // КЛЮЧЕВОЙ ФИКС: фильтруем поиск по нашему MatchType, иначе на 480 тонем в чужих лобби.
        SessionSearch->QuerySettings.Set(FName(TEXT("MatchType")), RD_MatchType, EOnlineComparisonOp::Equals);
        OnlineSessionPtr->FindSessions(*LocalPlayer->GetPreferredUniqueNetId(), SessionSearch.ToSharedRef());
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Cyan, TEXT("Find and Join Session"));
    }
}

void URDGameInstance::OnSessionCreated(FName InSessionName, bool InWasCreated)
{
    if (OnlineSessionPtr)
    {
        OnlineSessionPtr->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
    }
    if (InWasCreated)
    {
        GetWorld()->ServerTravel(TEXT("/Game/Level/RD_test_map?listen"), true);
    }
    GEngine->AddOnScreenDebugMessage(
        -1, 10.f, FColor::Cyan,
        FString::Printf(TEXT("In Session name = %s, In Was created = %d"), *InSessionName.ToString(), InWasCreated));
}

void URDGameInstance::OnSessionFound(bool InWasFound)
{
    if (!InWasFound)
    {
        return;
    }
    GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Yellow,
                                     FString::Printf(TEXT("Found Sessions: %d"), SessionSearch->SearchResults.Num()));
    for (const FOnlineSessionSearchResult& result : SessionSearch->SearchResults)
    {
        FString SessionId = result.GetSessionIdStr();
        FString UserName = result.Session.OwningUserName;

        FString MessageID = FString::Printf(TEXT("In Session name = %s"), *SessionId);
        FString MessageName = FString::Printf(TEXT("In Was created = %s"), *UserName);

        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Cyan, MessageID);
        GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Cyan, MessageName);

        FString MatchType;
        result.Session.SessionSettings.Get(FName(TEXT("MatchType")), MatchType);

        ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();

        if (OnlineSessionPtr.IsValid() && MatchType == RD_MatchType)
        {
            OnlineSessionPtr->AddOnJoinSessionCompleteDelegate_Handle(OnJoinSessionCompleteDelegate);
            OnlineSessionPtr->JoinSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, result);
        }
    }
}

void URDGameInstance::OnJoinSession(const FName SessionName, EOnJoinSessionCompleteResult::Type ResultType)
{
    if (ResultType == EOnJoinSessionCompleteResult::Type::Success)
    {
        APlayerController* playerController = GetWorld()->GetFirstPlayerController();
        if (playerController != nullptr && OnlineSessionPtr.IsValid())
        {
            FString ConnectionInfo;
            OnlineSessionPtr->GetResolvedConnectString(NAME_GameSession, ConnectionInfo);
            playerController->ClientTravel(ConnectionInfo, TRAVEL_Absolute);
        }
    }
}

void URDGameInstance::LoadPlayerData()
{
    if (URDSaveGame* LoadedGame = Cast<URDSaveGame>(UGameplayStatics::LoadGameFromSlot("PlayerData", 0)))
    {
        SetNickName(LoadedGame->PlayerNickName);
    }      
}

void URDGameInstance::SavePlayerData()
{
    if (URDSaveGame* SavedGame = Cast<URDSaveGame>(UGameplayStatics::CreateSaveGameObject(URDSaveGame::StaticClass())))
    {
        SavedGame->PlayerNickName = GetNickName();

        UGameplayStatics::SaveGameToSlot(SavedGame, "PlayerData", 0);
    }
}
