/*
 * GAMETEXT.S -- The messages of the game in English, and the table that finds
 * them, in the order of LocalText in LOCALTXT.h. The texts lie with the code. A
 * text that the table needs in two places is there twice.
 */

    .text

pCardUnformatted:
    .ascii  "Memory Card in Memory Card slot 1 is unformatted.\000"
    .align  2
pWinner:
    .ascii  "Winner!\000"
    .align  2
pLoser:
    .ascii  "Loser...\000"
    .align  2
pUnbelievable:
    .ascii  "Unbelievable!!!\000"
    .align  2
pYouveFoundEveryGap:
    .ascii  "You've found every gap!\000"
    .align  2
pYouShouldWorkAtNeversoft:
    .ascii  "You should work at Neversoft\000"
    .align  2
pYouveUnlocked:
    .ascii  "You've unlocked...\000"
    .align  2
pPrivateCarrera:
    .ascii  "Private Carrera\000"
    .align  2
pAwesomeJob:
    .ascii  "Awesome job!!!\000"
    .align  2
pYouveCleanedOutCareerMode:
    .ascii  "You've cleaned out career mode\000"
    .align  2
pCheatMenuNowActive:
    .ascii  "Cheat Menu now active, and...\000"
    .align  2
pCheatAvailable:
    .ascii  "cheat available\000"
    .align  2
pYouGet80sTony:
    .ascii  "You get 80's Tony!\000"
    .align  2
pSpiderManHasArrived:
    .ascii  "Spider-Man has arrived!\000"
    .align  2
pYouGetOfficerDick:
    .ascii  "You get 'Dick'! Officer, that is.\000"
    .align  2
pBeatTheGameWithOther:
    .ascii  "Beat the game with other\000"
    .align  2
pCharactersToUnlock:
    .ascii  "characters to unlock\000"
    .align  2
pAdditionalCheats:
    .ascii  "additional cheats...\000"
    .align  2
pBusPlant:
    .ascii  "Bus plant\000"
    .align  2
pTrainPlant:
    .ascii  "Train plant\000"
    .align  2
pCashIconsCleared:
    .ascii  "Cash Icons Cleared\000"
    .align  2
pNotBad:
    .ascii  "Not bad... You've medaled in\000"
    .align  2
pTakeABreak:
    .ascii  "every competition. Take a\000"
    .align  2
pEnjoyTheShow:
    .ascii  "break and enjoy the show.\000"
    .align  2
pSpecialsMaxed:
    .ascii  "Warning: specials maxed.&Unassign a special if you&want to buy more tricks.\000"
    .align  2
pTrickSetup:
    .ascii  "Trick setup\000"
    .align  2
pPickComboToModify:
    .ascii  "Pick button combo to modify\000"
    .align  2
pSelectNewTrickFor:
    .ascii  "Select new trick for\000"
    .align  2
pSpecialsUsed:
    .ascii  "Specials used\000"
    .align  2
pNOfN:
    .ascii  "%d of %d\000"
    .align  2
pScoreDisplay:
    .ascii  "Score display:\000"
    .align  2
pSaveData:
    .ascii  "Save data\000"
    .align  2
pCheats:
    .ascii  "Cheats\000"
    .align  2
pDisplayOptions:
    .ascii  "Display options\000"
    .align  2
pUnassignTrick:
    .ascii  "Unassign trick\000"
    .align  2
pScroll:
    .ascii  "Scroll\000"
    .align  2
pChangeLevel:
    .ascii  "Change level\000"
    .align  2
pPerfect:
    .ascii  "Perfect\000"
    .align  2
pSloppy:
    .ascii  "Sloppy\000"
    .align  2
pHandicap:
    .ascii  "Handicap\000"
    .align  2
pNoChange:
    .ascii  "No change\000"
    .align  2
pToStats:
    .ascii  "to stats\000"
    .align  2
pFromStats:
    .ascii  "from stats\000"
    .align  2
pAddN:
    .ascii  "add %d\000"
    .align  2
pSubtractN:
    .ascii  "subtract %d\000"
    .align  2
pWaitingFor:
    .ascii  "Waiting for\000"
    .align  2
pOtherPlayer:
    .ascii  "Other player\000"
    .align  2
pContinueWithoutSaving:
    .ascii  "Continue without saving\000"
    .align  2
pParkFilePrefix:
    .ascii  "THPS2 PARK- \000"
    .align  2
pCareerFilePrefix:
    .ascii  "THPS2 CAREER- \000"
    .align  2
pReplayFilePrefix:
    .ascii  "THPS2 REPLAY- \000"
    .align  2
pFileAlreadyExists:
    .ascii  "A file named&[%s]&already exists.  Please select a different name.\000"
    .align  2
pLoadingFile:
    .ascii  "Loading [%s]...&do not remove memory card&from memory card slot 1\000"
    .align  2
pScanningCard:
    .ascii  "Scanning memory card&in memory card slot 1\000"
    .align  2
pDeletingFile:
    .ascii  "Deleting&[%s]...&do not remove memory card from memory card slot 1\000"
    .align  2
pFileDeleted:
    .ascii  "[%s]&Deleted\000"
    .align  2
pPressSquareToDelete:
    .ascii  "Press square to delete\000"
    .align  2
pCareerType:
    .ascii  "career\000"
    .align  2
pReplayType:
    .ascii  "replay\000"
    .align  2
pParkType:
    .ascii  "park\000"
    .align  2
pOtherType:
    .ascii  "other\000"
    .align  2
pInitialPointsLeft:
    .ascii  "Initial points left:\000"
    .align  2
pSureYouWantToExit:
    .ascii  "Are you sure you want to exit?\000"
    .align  2
pUseInitialPoints:
    .ascii  "Use initial %d point%s?\000"
    .align  2
pUnusedPointsWillBeLost:
    .ascii  "%s&your %d unused point%s will be lost.\000"
    .align  2
pDeletedUpdateCareer:
    .ascii  "Delete successful.&Update career file?\000"
    .align  2
pPerfectBalance:
    .ascii  "Perfect balance\000"
    .align  2
pAlwaysSpecial:
    .ascii  "Always special\000"
    .align  2
pStudCheat:
    .ascii  "STUD\000"
    .align  2
pWeightCheat:
    .ascii  "Weight\000"
    .align  2
pWireframe:
    .ascii  "Wireframe\000"
    .align  2
pSlowNic:
    .ascii  "Slow-Nic\000"
    .align  2
pBigHead:
    .ascii  "Big head\000"
    .align  2
pKidMode:
    .ascii  "Kid mode\000"
    .align  2
pSimMode:
    .ascii  "Sim mode\000"
    .align  2
pSmooth:
    .ascii  "Smooth\000"
    .align  2
pBigBoard:
    .ascii  "Big board\000"
    .align  2
pHighLevels:
    .ascii  "High levels\000"
    .align  2
pWideLevels:
    .ascii  "Wide levels\000"
    .align  2
pMoonPhysics:
    .ascii  "Moon physics\000"
    .align  2
pDiscoMode:
    .ascii  "Disco mode\000"
    .align  2
pLevelFlip:
    .ascii  "Level flip\000"
    .align  2
pMcSqueeb:
    .ascii  "McSqueeb\000"
    .align  2
pSpiderMan:
    .ascii  "Spider-Man\000"
    .align  2
pOfficerDick:
    .ascii  "Officer Dick\000"
    .align  2
pPromptSelect:
    .ascii  "Select\000"
    .align  2
pPromptAccept:
    .ascii  "Accept\000"
    .align  2
pPromptBack:
    .ascii  "Back\000"
    .align  2
pPromptChange:
    .ascii  "Change\000"
    .align  2
pPromptRotate:
    .ascii  "Rotate\000"
    .align  2
pPromptDelete:
    .ascii  "Delete\000"
    .align  2
pPromptLoad:
    .ascii  "Load\000"
    .align  2
pPromptBio:
    .ascii  "Bio\000"
    .align  2
pYes:
    .ascii  "yes\000"
    .align  2
pNo:
    .ascii  "no\000"
    .align  2
pBonus100:
    .ascii  "Bonus 100\000"
    .align  2
pBonus200:
    .ascii  "Bonus 200\000"
    .align  2
pBonus500:
    .ascii  "Bonus 500\000"
    .align  2
pCash250:
    .ascii  "250 Bucks!!!\000"
    .align  2
pCash50:
    .ascii  "50 Bucks\000"
    .align  2
pCash100:
    .ascii  "100 Bucks!\000"
    .align  2
pLevelGoalsOf:
    .ascii  "%s Level Goals\000"
    .align  2
pCareerTotal:
    .ascii  "Career Total\000"
    .align  2
pCongratulations:
    .ascii  "Congratulations\000"
    .align  2
pYouOpenedALevel:
    .ascii  "You opened a new level\000"
    .align  2
pGoThereNow:
    .ascii  "Go there now?\000"
    .align  2
pDone:
    .ascii  "Done\000"
    .align  2
pRemember:
    .ascii  "Remember:\000"
    .align  2
pYouCanSpendYour:
    .ascii  "YOU CAN SPEND Your\000"
    .align  2
pEarningsOnNew:
    .ascii  "EARNINGS ON NEW\000"
    .align  2
pStatsTricksAndDecks:
    .ascii  "STATS, TRICKS AND DECKS\000"
    .align  2
pSpendNow:
    .ascii  "DO THIS NOW?\000"
    .align  2
pTip:
    .ascii  "Tip:\000"
    .align  2
pTipBuyStatsAndDecks:
    .ascii  "Buy stats and decks\000"
    .align  2
pTipImproveYourSkills:
    .ascii  "to improve your skills.\000"
    .align  2
pTipBlank:
    .ascii  " \000"
    .align  2
pTipDoThisNow:
    .ascii  "DO THIS NOW?\000"
    .align  2
pYoureIt:
    .ascii  "You're It\000"
    .align  2
pRunAway:
    .ascii  "Run Away\000"
    .align  2
pTenSeconds:
    .ascii  "10 Seconds\000"
    .align  2
pPlayerOneIsIt:
    .ascii  "Player One Is It\000"
    .align  2
pPlayerTwoIsIt:
    .ascii  "Player Two Is It\000"
    .align  2
pDemoMode:
    .ascii  "demo mode\000"
    .align  2
pPlayer1:
    .ascii  "Player 1\000"
    .align  2
pPlayer2:
    .ascii  "Player 2\000"
    .align  2
pTags:
    .ascii  "Tags\000"
    .align  2
pSteals:
    .ascii  "Steals\000"
    .align  2
pHighScoreShort:
    .ascii  "high\000"
    .align  2
pWins:
    .ascii  "wins\000"
    .align  2
pLosses:
    .ascii  "Losses\000"
    .align  2
pStreak:
    .ascii  "Streak\000"
    .align  2
pSelectTime:
    .ascii  "Select Time\000"
    .align  2
pPlayer1SetScore:
    .ascii  "Player 1 Set Score\000"
    .align  2
pPlayer2SetScore:
    .ascii  "Player 2 Set Score\000"
    .align  2
pPlayer1Match:
    .ascii  "Player 1 Match\000"
    .align  2
pPlayer2Match:
    .ascii  "Player 2 Match\000"
    .align  2
pTimeIsUp:
    .ascii  "Time is up\000"
    .align  2
pGameOver:
    .ascii  "Game Over\000"
    .align  2
pTie:
    .ascii  "Tie\000"
    .align  2
pPlayerTwoWins:
    .ascii  "Player two wins\000"
    .align  2
pPlayerOneWins:
    .ascii  "Player one wins\000"
    .align  2
pNoScoreSwitch:
    .ascii  "NO SCORE   SWITCH\000"
    .align  2
pPush:
    .ascii  "Push\000"
    .align  2
pYouAreAn:
    .ascii  "You are an\000"
    .align  2
pYouAreA:
    .ascii  "you are a\000"
    .align  2
pSwitch:
    .ascii  "Switch\000"
    .align  2
pDraw:
    .ascii  "Draw\000"
    .align  2
pScoreSetAt:
    .ascii  "Score Set At %d\000"
    .align  2
pGoingFor:
    .ascii  "Going For %d\000"
    .align  2
pYouScored:
    .ascii  "You scored %d\000"
    .align  2
pPlayerOneScore:
    .ascii  "player one %d\000"
    .align  2
pPlayerTwoScore:
    .ascii  "player two %d\000"
    .align  2
pEnterHorseWord:
    .ascii  "Enter horse word:\000"
    .align  2
pOneMinute:
    .ascii  "One Minute\000"
    .align  2
pTwoMinutes:
    .ascii  "Two Minutes\000"
    .align  2
pFiveMinutes:
    .ascii  "Five Minutes\000"
    .align  2
pTenMinutes:
    .ascii  "Ten Minutes\000"
    .align  2
pLevelGoals:
    .ascii  "Level Goals\000"
    .align  2
pEndGame:
    .ascii  "End Game\000"
    .align  2
pEndRun:
    .ascii  "End Run\000"
    .align  2
pNoVideoFiles:
    .ascii  "No replay files\000"
    .align  2
pNoCareerFiles:
    .ascii  "No career files\000"
    .align  2
pSaveCareerQM:
    .ascii  "Save Career?\000"
    .align  2
pPressStart:
    .ascii  "Press start\000"
    .align  2
pOn:
    .ascii  "On\000"
    .align  2
pOff:
    .ascii  "Off\000"
    .align  2
pPlayReplay:
    .ascii  "Play Replay\000"
    .align  2
pHighlights:
    .ascii  "Highlights\000"
    .align  2
pSaveVideo:
    .ascii  "Save Replay\000"
    .align  2
pSaveVideoToDisk:
    .ascii  "Save Video To Disk\000"
    .align  2
pLoadVideo:
    .ascii  "Load Replay\000"
    .align  2
pExit:
    .ascii  "Exit\000"
    .align  2
pSaveCareer:
    .ascii  "Save Career\000"
    .align  2
pRetry:
    .ascii  "Retry\000"
    .align  2
pRestart:
    .ascii  "Restart Competition\000"
    .align  2
pSelectLevel:
    .ascii  "Level Select\000"
    .align  2
pBackToEditor:
    .ascii  "Back to Editor\000"
    .align  2
pSpendSomeCash:
    .ascii  "Spend Some Cash\000"
    .align  2
pWatchReplay:
    .ascii  "Watch replay\000"
    .align  2
pMainMenu:
    .ascii  "Main Menu\000"
    .align  2
pYouClearedAGoal:
    .ascii  "You cleared a goal\000"
    .align  2
pYouClearedNGoals:
    .ascii  "You cleared %d goals!\000"
    .align  2
pStatistics:
    .ascii  "Statistics\000"
    .align  2
pTotalScore:
    .ascii  "Total Score\000"
    .align  2
pHighScore:
    .ascii  "High Score\000"
    .align  2
pGoalsCleared:
    .ascii  "Goals Cleared\000"
    .align  2
pTricksLanded:
    .ascii  "Tricks Landed\000"
    .align  2
pBails:
    .ascii  "Bails\000"
    .align  2
pBestCombo:
    .ascii  "Best Combo\000"
    .align  2
pNone:
    .ascii  "None\000"
    .align  2
pBestComboNTricksNPoints:
    .ascii  "Best Combo - %d Tricks - %d Points\000"
    .align  2
pBestComboNTrickNPoints:
    .ascii  "Best Combo - %d Trick - %d Points\000"
    .align  2
pAreYouSure:
    .ascii  "Are you sure?\000"
    .align  2
pCarPlant:
    .ascii  "Car plant\000"
    .align  2
pBullPlant:
    .ascii  "Bull plant\000"
    .align  2
pNextHeat:
    .ascii  "Next Heat\000"
    .align  2
pEndComp:
    .ascii  "End Competition\000"
    .align  2
pReturnToCompetition:
    .ascii  "Return to competition\000"
    .align  2
pBlueSteals:
    .ascii  "blue steals!\000"
    .align  2
pRedSteals:
    .ascii  "red steals!\000"
    .align  2
pHighScores:
    .ascii  "%s high scores\000"
    .align  2
pHorsePlayTo:
    .ascii  "Play to:\000"
    .align  2
pHorseChangeWord:
    .ascii  "Change word\000"
    .align  2
pChangeSoundLevels:
    .ascii  "Sound Levels\000"
    .align  2
pSFXLevel:
    .ascii  "SFX level\000"
    .align  2
pMusicLevel:
    .ascii  "Music level\000"
    .align  2
pSkipTrack:
    .ascii  "Skip track\000"
    .align  2
pBackToMainMenu:
    .ascii  "Back\000"
    .align  2
pYouGetTheLetter:
    .ascii  "You get the letter\000"
    .align  2
pUpdateSaveFile:
    .ascii  "Update save file\000"
    .align  2
pReplayInstructions1:
    .ascii  "{X to exit   Square to pause}\000"
    .align  2
pReplayInstructions2:
    .ascii  "{Circle to frame advance}\000"
    .align  2
pPressXToContinue:
    .ascii  "Press X to continue\000"
    .align  2
pNextPlayer:
    .ascii  "Next Player\000"
    .align  2
pCustomSkaterRoster:
    .ascii  "Custom Skater Roster\000"
    .align  2
pRosterBack:
    .ascii  "Back\000"
    .align  2
pRosterContinue:
    .ascii  "Continue\000"
    .align  2
pAppearance:
    .ascii  "Appearance\000"
    .align  2
pBuyStats:
    .ascii  "Buy stats\000"
    .align  2
pBuyTricks:
    .ascii  "Buy tricks\000"
    .align  2
pEditTricks:
    .ascii  "Edit tricks\000"
    .align  2
pSkateShop:
    .ascii  "Skate shop\000"
    .align  2
pStyle:
    .ascii  "Style\000"
    .align  2
pLoadCharacter:
    .ascii  "Load character\000"
    .align  2
pLoading:
    .ascii  "Loading...\000"
    .align  2
pChooseSkater:
    .ascii  "Choose skater\000"
    .align  2
pPlayer:
    .ascii  "Player\000"
    .align  2
pDifficulty:
    .ascii  "Difficulty\000"
    .align  2
pAmateur:
    .ascii  "Amateur\000"
    .align  2
pPro:
    .ascii  "Pro\000"
    .align  2
pInsane:
    .ascii  "Insane\000"
    .align  2
pNumberOfPlayers:
    .ascii  "Number of players\000"
    .align  2
pThreeGolds1:
    .ascii  "You've done it! 3 Golds!\000"
    .align  2
pThreeGolds2:
    .ascii  "You've triumphed as the\000"
    .align  2
pThreeGolds3:
    .ascii  "top Pro in the land.\000"
    .align  2
pThreeGolds4:
    .ascii  "Check out your video then\000"
    .align  2
pThreeGolds5:
    .ascii  "get out and go skate!\000"
    .align  2
pThreeMedals1:
    .ascii  "Three medals is a nice\000"
    .align  2
pThreeMedals2:
    .ascii  "effort. But you'll need\000"
    .align  2
pThreeMedals3:
    .ascii  "to collect all golds if\000"
    .align  2
pThreeMedals4:
    .ascii  "you want to be the best!\000"
    .align  2
pYouWinTheGold:
    .ascii  "You win the gold!\000"
    .align  2
pYouWinTheSilver:
    .ascii  "You win the silver!\000"
    .align  2
pYouWinTheBronze:
    .ascii  "You win the bronze!\000"
    .align  2
pYouLose:
    .ascii  "You lose\000"
    .align  2
pFirstPlace:
    .ascii  "1st place\000"
    .align  2
pSecondPlace:
    .ascii  "2nd place\000"
    .align  2
pThirdPlace:
    .ascii  "3rd place\000"
    .align  2
pCompetitionStandings:
    .ascii  "Competition Standings\000"
    .align  2
pHeat:
    .ascii  "Heat\000"
    .align  2
pTotal:
    .ascii  "Total\000"
    .align  2
pPlayerUpNext:
    .ascii  "Player %d up next!\000"
    .align  2
pPrizeMoney:
    .ascii  "Prize money:\000"
    .align  2
pPlayerHeatOver:
    .ascii  "Player %d heat %d over!\000"
    .align  2
pJudgesScores:
    .ascii  "Judges scores\000"
    .align  2
pJudge:
    .ascii  "Judge\000"
    .align  2
pPlayerGo:
    .ascii  "Player %d go!\000"
    .align  2
pPlayerGetReady:
    .ascii  "Player %d get ready!\000"
    .align  2
pScore:
    .ascii  "Score\000"
    .align  2
pLoadingLevel:
    .ascii  "Loading\000"
    .align  2
pContinueCareer:
    .ascii  "Continue career\000"
    .align  2
pNewCareer:
    .ascii  "New career\000"
    .align  2
pLoadCareer:
    .ascii  "Load career\000"
    .align  2
pName:
    .ascii  "Name\000"
    .align  2
pHometown:
    .ascii  "Hometown\000"
    .align  2
pAge:
    .ascii  "Age\000"
    .align  2
pBioStyle:
    .ascii  "Style\000"
    .align  2
pStance:
    .ascii  "Stance\000"
    .align  2
pBioWeight:
    .ascii  "Weight\000"
    .align  2
pMusic:
    .ascii  "Music\000"
    .align  2
pComplexion:
    .ascii  "Complexion\000"
    .align  2
pHead:
    .ascii  "Head\000"
    .align  2
pCapColor:
    .ascii  "Cap color\000"
    .align  2
pTorso:
    .ascii  "Torso\000"
    .align  2
pLogo:
    .ascii  "Logo\000"
    .align  2
pTattoo:
    .ascii  "Tattoo\000"
    .align  2
pShirtColor:
    .ascii  "Shirt color\000"
    .align  2
pSleeveColor:
    .ascii  "Sleeve color\000"
    .align  2
pLegs:
    .ascii  "Legs\000"
    .align  2
pPantsColor:
    .ascii  "Pants color\000"
    .align  2
pShins:
    .ascii  "Shins\000"
    .align  2
pShoes:
    .ascii  "Shoes\000"
    .align  2
pNoneWorn:
    .ascii  "None\000"
    .align  2
pUnavailable:
    .ascii  "Unavailable\000"
    .align  2
pLbs:
    .ascii  "lbs\000"
    .align  2
pEnterName:
    .ascii  "Enter name:\000"
    .align  2
pEnterHometown:
    .ascii  "Enter hometown:\000"
    .align  2
pType:
    .ascii  "Type\000"
    .align  2
pSaveSkaterIntoCareer:
    .ascii  "Save skater into career file\000"
    .align  2
pSureToDelete:
    .ascii  "Are you sure?\000"
    .align  2
pUnsavedSkatersWillBeLost:
    .ascii  "Warning: Unsaved skaters will be lost if you turn off your Playstation without saving. Continue?\000"
    .align  2
pDeleteSkater:
    .ascii  "Do you want to delete&[%s]?\000"
    .align  2
pLoadingOverwrites1:
    .ascii  "Warning: loading a\000"
    .align  2
pLoadingOverwrites2:
    .ascii  "character into this\000"
    .align  2
pLoadingOverwrites3:
    .ascii  "space will overwrite\000"
    .align  2
pLoadingOverwrites4:
    .ascii  "[%s].\000"
    .align  2
pChooseASkaterToLoad:
    .ascii  "Choose a skater to load\000"
    .align  2
pSkater:
    .ascii  "Skater\000"
    .align  2
pEmptySkaterSlot:
    .ascii  "--EMPTY--\000"
    .align  2
pTwoPlayerGames:
    .ascii  "2 player games\000"
    .align  2
pTrickAttack:
    .ascii  "Trick attack\000"
    .align  2
pGraffiti:
    .ascii  "Graffiti\000"
    .align  2
pHorse:
    .ascii  "Horse\000"
    .align  2
pTag:
    .ascii  "Tag\000"
    .align  2
pFreeSkate:
    .ascii  "Free Skate\000"
    .align  2
pMultiplayer:
    .ascii  "Multiplayer\000"
    .align  2
pContest:
    .ascii  "Contest\000"
    .align  2
pPlayer1Controls:
    .ascii  "Player 1 controls\000"
    .align  2
pPlayer2Controls:
    .ascii  "Player 2 controls\000"
    .align  2
pControls:
    .ascii  "Player %d controls\000"
    .align  2
pSoundLevels:
    .ascii  "Sound levels\000"
    .align  2
pMovies:
    .ascii  "Movies\000"
    .align  2
pMemoryCardMenu:
    .ascii  "Memory card\000"
    .align  2
pHighScoresMenu:
    .ascii  "High scores\000"
    .align  2
pTrickTips:
    .ascii  "Trick tips:\000"
    .align  2
pBackToMain:
    .ascii  "Back to main\000"
    .align  2
pCinematics:
    .ascii  "Cinematics\000"
    .align  2
pGameCredits:
    .ascii  "Game credits\000"
    .align  2
pMusicCredits:
    .ascii  "Music credits\000"
    .align  2
pMatHoffmanDemo:
    .ascii  "Mat Hoffman demo\000"
    .align  2
pGapsBack:
    .ascii  "Back\000"
    .align  2
pGapChecklist:
    .ascii  "Gap checklist\000"
    .align  2
pLoadData:
    .ascii  "Load data\000"
    .align  2
pLoadReplay:
    .ascii  "Load replay\000"
    .align  2
pGapsFound:
    .ascii  "%d of %d gaps\000"
    .align  2
pL1:
    .ascii  "L1\000"
    .align  2
pL2:
    .ascii  "L2\000"
    .align  2
pR1:
    .ascii  "R1\000"
    .align  2
pR2:
    .ascii  "R2\000"
    .align  2
pSpinLeft:
    .ascii  "Spin left\000"
    .align  2
pSpinRight:
    .ascii  "Spin right\000"
    .align  2
pNollie:
    .ascii  "Nollie\000"
    .align  2
pSwitchControl:
    .ascii  "Switch\000"
    .align  2
pVibration:
    .ascii  "Vibration:\000"
    .align  2
pAutoKick:
    .ascii  "Autokick:\000"
    .align  2
pResetToDefaults:
    .ascii  "Reset to defaults\000"
    .align  2
pFlipTricks:
    .ascii  "Flip tricks\000"
    .align  2
pGrabTricks:
    .ascii  "Grab tricks\000"
    .align  2
pGrinds:
    .ascii  "Grinds\000"
    .align  2
pLipTricks:
    .ascii  "Lip tricks\000"
    .align  2
pSpecials:
    .ascii  "Specials\000"
    .align  2
pAvailable:
    .ascii  "Available\000"
    .align  2
pEmpty:
    .ascii  "Empty\000"
    .align  2
pUnassignTrickItem:
    .ascii  "Unassign trick\000"
    .align  2
pSpendOnTrick:
    .ascii  "Spend $%d on %s?\000"
    .align  2
pCashTotal:
    .ascii  "Cash total\000"
    .align  2
pNextPoint:
    .ascii  "Next point\000"
    .align  2
pSpendOnPoints:
    .ascii  "Spend $%d on %d point%s?\000"
    .align  2
pStatAir:
    .ascii  "Air\000"
    .align  2
pStatHangTime:
    .ascii  "Hang time\000"
    .align  2
pStatOllie:
    .ascii  "Ollie\000"
    .align  2
pStatSpeed:
    .ascii  "Speed\000"
    .align  2
pStatSpin:
    .ascii  "Spin\000"
    .align  2
pStatLanding:
    .ascii  "Landing\000"
    .align  2
pStatSwitch:
    .ascii  "Switch\000"
    .align  2
pStatRailBalance:
    .ascii  "Rail bal\000"
    .align  2
pStatLipBalance:
    .ascii  "Lip bal\000"
    .align  2
pStatManuals:
    .ascii  "Manuals\000"
    .align  2
pEditorContinue:
    .ascii  "Continue\000"
    .align  2
pTestPlay:
    .ascii  "Test Play\000"
    .align  2
pTest2P:
    .ascii  "Test 2P\000"
    .align  2
pNewPark:
    .ascii  "New Park\000"
    .align  2
pSetTheme:
    .ascii  "Set Theme\000"
    .align  2
pEditorSave:
    .ascii  "Save\000"
    .align  2
pEditorLoad:
    .ascii  "Load\000"
    .align  2
pPreMadeParks:
    .ascii  "Pre-made parks\000"
    .align  2
pExitEditor:
    .ascii  "Exit Editor\000"
    .align  2
pSize16By16:
    .ascii  "16 by 16\000"
    .align  2
pSize24By24:
    .ascii  "24 by 24\000"
    .align  2
pSize30By30:
    .ascii  "30 by 30\000"
    .align  2
pSize30By18:
    .ascii  "30 by 18\000"
    .align  2
pSize60By6:
    .ascii  "60 by 6\000"
    .align  2
pPowerPlant:
    .ascii  "Power Plant\000"
    .align  2
pIndustrial:
    .ascii  "Industrial\000"
    .align  2
pOutdoor:
    .ascii  "Outdoor\000"
    .align  2
pSchool:
    .ascii  "School\000"
    .align  2
pSaveParkBeforeQuitting:
    .ascii  "Save park before quitting?\000"
    .align  2
pSaveOverThisFile:
    .ascii  "Save over this file?\000"
    .align  2
pEraseCurrentPark:
    .ascii  "Erase current park?\000"
    .align  2
pGapMenu:
    .ascii  "Gap Menu\000"
    .align  2
pGapDone:
    .ascii  "Done\000"
    .align  2
pNameGap:
    .ascii  "Name Gap\000"
    .align  2
pSetPointValue:
    .ascii  "Set Point Value\000"
    .align  2
pSetGapType:
    .ascii  "Set Gap Type\000"
    .align  2
pAdjust:
    .ascii  "Adjust\000"
    .align  2
pAirGap:
    .ascii  "Air gap\000"
    .align  2
pRailGap:
    .ascii  "Rail gap\000"
    .align  2
pManualGap:
    .ascii  "Manual gap\000"
    .align  2
pWallrideGap:
    .ascii  "Wallride gap\000"
    .align  2
pEnterGapName:
    .ascii  "Enter gap name\000"
    .align  2
pChoosePointValueForGap:
    .ascii  "Choose point value for gap\000"
    .align  2
pCurrentValue:
    .ascii  "Current value\000"
    .align  2
pCurrentType:
    .ascii  "Current type: %s\000"
    .align  2
pPleaseReinsert:
    .ascii  "Please Reinsert\000"
    .align  2
pReinsertController1:
    .ascii  "Controller 1\000"
    .align  2
pAdjustLeftEdge:
    .ascii  "adjust left edge \000"
    .align  2
pAdjustRightEdge:
    .ascii  "adjust right edge \000"
    .align  2
pEditorView:
    .ascii  "view \000"
    .align  2
pEditorPiece:
    .ascii  "piece \000"
    .align  2
pEditorPlace:
    .ascii  "place \000"
    .align  2
pEditorErase:
    .ascii  "erase \000"
    .align  2
pEditorGap:
    .ascii  "gap \000"
    .align  2
pEditorOkay:
    .ascii  "okay \000"
    .align  2
pEditorEdit:
    .ascii  "edit \000"
    .align  2
pEditorSelect:
    .ascii  "select \000"
    .align  2
pEditorAccept:
    .ascii  "accept\000"
    .align  2
pSwitchToOtherSide:
    .ascii  "L1/R1: switch to other side\000"
    .align  2
pSelectFirstPiece:
    .ascii  "select first piece to start gap from\000"
    .align  2
pSelectSecondPiece:
    .ascii  "select second piece to end gap on\000"
    .align  2
pPieceAlreadyInGap:
    .ascii  "piece already part of another gap\000"
    .align  2
pPressXToEdit:
    .ascii  "press x to edit: %s\000"
    .align  2
pParkIsFull:
    .ascii  "park is full\000"
    .align  2
pUnlockInCareerMode:
    .ascii  "unlock in career mode\000"
    .align  2
pUnlockWith:
    .ascii  "unlock with %s\000"
    .align  2
pLoose:
    .ascii  "Loose\000"
    .align  2
pMedium:
    .ascii  "Medium\000"
    .align  2
pTight:
    .ascii  "Tight\000"
    .align  2
pSpendOnDeck:
    .ascii  "Spend $%d on deck?\000"
    .align  2
pCash:
    .ascii  "cash\000"
    .align  2
pCost:
    .ascii  "cost\000"
    .align  2
pSponsor:
    .ascii  "Sponsor \000"
    .align  2
pTrucks:
    .ascii  "Trucks \000"
    .align  2
pDeck:
    .ascii  "Deck \000"
    .align  2
pPlay:
    .ascii  "Play\000"
    .align  2
pMenuBack:
    .ascii  "Back\000"
    .align  2
pMemoryCard:
    .ascii  "Memory Card\000"
    .align  2
pCantPlayCustomPark:
    .ascii  "Can't Play Custom Park\000"
    .align  2
pInCareerMode:
    .ascii  "in career mode\000"
    .align  2
pNeedDollars:
    .ascii  "need %d dollars\000"
    .align  2
pNeed1Medal:
    .ascii  "need 1 medal\000"
    .align  2
pNeedMedals:
    .ascii  "need %d medals\000"
    .align  2
pToUnlockLevel:
    .ascii  "to unlock level\000"
    .align  2
pPlayCareerMode:
    .ascii  "play career mode\000"
    .align  2
pViewGoals:
    .ascii  "View Goals\000"
    .align  2
pPaused:
    .ascii  "Paused\000"
    .align  2
pContinue:
    .ascii  "Continue\000"
    .align  2
pSave:
    .ascii  "Save game ?\000"
    .align  2
pQuit:
    .ascii  "Quit\000"
    .align  2
pPleaseReinsertController:
    .ascii  "Please reinsert controller\000"
    .align  2
pEnterCheat:
    .ascii  "enter cheat\000"
    .align  2
pToGoBack:
    .ascii  "go back\000"
    .align  2
pToSelect:
    .ascii  "select\000"
    .align  2
pToAccept:
    .ascii  "accept\000"
    .align  2
pLevelSelect:
    .ascii  "select level\000"
    .align  2
pSkipToRestart:
    .ascii  "skip to restart\000"
    .align  2
pAccept:
    .ascii  "accept\000"
    .align  2
pCancel:
    .ascii  "cancel\000"
    .align  2
pPressAnyButton:
    .ascii  "press any button\000"
    .align  2
pReallyQuit:
    .ascii  "really quit ?\000"
    .align  2
pCheckingCard:
    .ascii  "Scanning memory card in memory card slot 1\000"
    .align  2
pInsufficientFreeBlocks:
    .ascii  "Insufficient free blocks on your memory card.&insert a memory card with at least %d free block%s or delete %d block%s using the console's internal memory card manager\000"
    .align  2
pCardHasNoFiles:
    .ascii  "Memory Card in memory card slot 1 has no thps2 %s files\000"
    .align  2
pWantToFormat:
    .ascii  "Memory Card in Memory Card slot 1 is unformatted. Do you want to format?\000"
    .align  2
pWantToOverwrite:
    .ascii  "Do you want to overwrite&[%s]?\000"
    .align  2
pWantToDelete:
    .ascii  "Do you want to delete&[%s]?\000"
    .align  2
pBlock:
    .ascii  "block\000"
    .align  2
pEmptySlot:
    .ascii  "empty slot\000"
    .align  2
pSaving:
    .ascii  "Saving&[%s]...&do not remove memory card from memory card slot 1\000"
    .align  2
pFormatting:
    .ascii  "Formatting...&do not remove memory card from memory card slot 1\000"
    .align  2
pSaveFailed:
    .ascii  "save failed\000"
    .align  2
pSaveSuccessful:
    .ascii  "save successful\000"
    .align  2
pLoadFailed:
    .ascii  "load failed\000"
    .align  2
pFormatFailed:
    .ascii  "format failed\000"
    .align  2
pFormatComplete:
    .ascii  "format successful\000"
    .align  2
pDeleteFailed:
    .ascii  "delete failed\000"
    .align  2
pLoadingCareerFile:
    .ascii  "Loading&[%s]...&do not remove memory card from memory card slot 1\000"
    .align  2
pSelectFileToSave:
    .ascii  "select a file to save\000"
    .align  2
pSelectFileToLoad:
    .ascii  "select a file to load\000"
    .align  2
pEnterAName:
    .ascii  "enter a name\000"
    .align  2
pCardNotInserted:
    .ascii  "memory card is not inserted in memory card slot 1\000"
    .align  2
pBadCard:
    .ascii  "bad memory card in memory card slot 1.&please insert a new card.\000"
    .align  2
pBlocksNeeded:
    .ascii  "blocks needed\000"
    .align  2
pBlocksFree:
    .ascii  "blocks free\000"
    .align  2
pSPickup:
    .ascii  "S\000"
    .align  2
pKPickup:
    .ascii  "K\000"
    .align  2
pAPickup:
    .ascii  "A\000"
    .align  2
pTPickup:
    .ascii  "T\000"
    .align  2
pEPickup:
    .ascii  "E\000"
    .align  2

    .data
    .align  2
    .globl  GameText
GameText:
    .word   pCardUnformatted
    .word   pWinner
    .word   pLoser
    .word   pUnbelievable
    .word   pYouveFoundEveryGap
    .word   pYouShouldWorkAtNeversoft
    .word   pYouveUnlocked
    .word   pPrivateCarrera
    .word   pAwesomeJob
    .word   pYouveCleanedOutCareerMode
    .word   pCheatMenuNowActive
    .word   pCheatAvailable
    .word   pYouGet80sTony
    .word   pSpiderManHasArrived
    .word   pYouGetOfficerDick
    .word   pBeatTheGameWithOther
    .word   pCharactersToUnlock
    .word   pAdditionalCheats
    .word   pBusPlant
    .word   pTrainPlant
    .word   pCashIconsCleared
    .word   pNotBad
    .word   pTakeABreak
    .word   pEnjoyTheShow
    .word   pSpecialsMaxed
    .word   pTrickSetup
    .word   pPickComboToModify
    .word   pSelectNewTrickFor
    .word   pSpecialsUsed
    .word   pNOfN
    .word   pScoreDisplay
    .word   pSaveData
    .word   pCheats
    .word   pDisplayOptions
    .word   pUnassignTrick
    .word   pScroll
    .word   pChangeLevel
    .word   pPerfect
    .word   pSloppy
    .word   pHandicap
    .word   pNoChange
    .word   pToStats
    .word   pFromStats
    .word   pAddN
    .word   pSubtractN
    .word   pWaitingFor
    .word   pOtherPlayer
    .word   pContinueWithoutSaving
    .word   pParkFilePrefix
    .word   pCareerFilePrefix
    .word   pReplayFilePrefix
    .word   pFileAlreadyExists
    .word   pLoadingFile
    .word   pScanningCard
    .word   pDeletingFile
    .word   pFileDeleted
    .word   pPressSquareToDelete
    .word   pCareerType
    .word   pReplayType
    .word   pParkType
    .word   pOtherType
    .word   pInitialPointsLeft
    .word   pSureYouWantToExit
    .word   pUseInitialPoints
    .word   pUnusedPointsWillBeLost
    .word   pDeletedUpdateCareer
    .word   pPerfectBalance
    .word   pAlwaysSpecial
    .word   pStudCheat
    .word   pWeightCheat
    .word   pWireframe
    .word   pSlowNic
    .word   pBigHead
    .word   pKidMode
    .word   pSimMode
    .word   pSmooth
    .word   pBigBoard
    .word   pHighLevels
    .word   pWideLevels
    .word   pMoonPhysics
    .word   pDiscoMode
    .word   pLevelFlip
    .word   pMcSqueeb
    .word   pSpiderMan
    .word   pOfficerDick
    .word   pPromptSelect
    .word   pPromptAccept
    .word   pPromptBack
    .word   pPromptChange
    .word   pPromptRotate
    .word   pPromptDelete
    .word   pPromptLoad
    .word   pPromptBio
    .word   pYes
    .word   pNo
    .word   pBonus100
    .word   pBonus200
    .word   pBonus500
    .word   pCash250
    .word   pCash50
    .word   pCash100
    .word   pLevelGoalsOf
    .word   pCareerTotal
    .word   pCongratulations
    .word   pYouOpenedALevel
    .word   pGoThereNow
    .word   pDone
    .word   pRemember
    .word   pYouCanSpendYour
    .word   pEarningsOnNew
    .word   pStatsTricksAndDecks
    .word   pSpendNow
    .word   pTip
    .word   pTipBuyStatsAndDecks
    .word   pTipImproveYourSkills
    .word   pTipBlank
    .word   pTipDoThisNow
    .word   pYoureIt
    .word   pRunAway
    .word   pTenSeconds
    .word   pPlayerOneIsIt
    .word   pPlayerTwoIsIt
    .word   pDemoMode
    .word   pPlayer1
    .word   pPlayer2
    .word   pTags
    .word   pSteals
    .word   pHighScoreShort
    .word   pWins
    .word   pLosses
    .word   pStreak
    .word   pSelectTime
    .word   pPlayer1SetScore
    .word   pPlayer2SetScore
    .word   pPlayer1Match
    .word   pPlayer2Match
    .word   pTimeIsUp
    .word   pGameOver
    .word   pTie
    .word   pPlayerTwoWins
    .word   pPlayerOneWins
    .word   pNoScoreSwitch
    .word   pPush
    .word   pYouAreAn
    .word   pYouAreA
    .word   pSwitch
    .word   pDraw
    .word   pScoreSetAt
    .word   pGoingFor
    .word   pYouScored
    .word   pPlayerOneScore
    .word   pPlayerTwoScore
    .word   pEnterHorseWord
    .word   pOneMinute
    .word   pTwoMinutes
    .word   pFiveMinutes
    .word   pTenMinutes
    .word   pLevelGoals
    .word   pEndGame
    .word   pEndRun
    .word   pNoVideoFiles
    .word   pNoCareerFiles
    .word   pSaveCareerQM
    .word   pPressStart
    .word   pOn
    .word   pOff
    .word   pPlayReplay
    .word   pHighlights
    .word   pSaveVideo
    .word   pSaveVideoToDisk
    .word   pLoadVideo
    .word   pExit
    .word   pSaveCareer
    .word   pRetry
    .word   pRestart
    .word   pSelectLevel
    .word   pBackToEditor
    .word   pSpendSomeCash
    .word   pWatchReplay
    .word   pMainMenu
    .word   pYouClearedAGoal
    .word   pYouClearedNGoals
    .word   pStatistics
    .word   pTotalScore
    .word   pHighScore
    .word   pGoalsCleared
    .word   pTricksLanded
    .word   pBails
    .word   pBestCombo
    .word   pNone
    .word   pBestComboNTricksNPoints
    .word   pBestComboNTrickNPoints
    .word   pAreYouSure
    .word   pCarPlant
    .word   pBullPlant
    .word   pNextHeat
    .word   pEndComp
    .word   pReturnToCompetition
    .word   pBlueSteals
    .word   pRedSteals
    .word   pHighScores
    .word   pHorsePlayTo
    .word   pHorseChangeWord
    .word   pChangeSoundLevels
    .word   pSFXLevel
    .word   pMusicLevel
    .word   pSkipTrack
    .word   pBackToMainMenu
    .word   pYouGetTheLetter
    .word   pUpdateSaveFile
    .word   pReplayInstructions1
    .word   pReplayInstructions2
    .word   pPressXToContinue
    .word   pNextPlayer
    .word   pCustomSkaterRoster
    .word   pRosterBack
    .word   pRosterContinue
    .word   pAppearance
    .word   pBuyStats
    .word   pBuyTricks
    .word   pEditTricks
    .word   pSkateShop
    .word   pStyle
    .word   pLoadCharacter
    .word   pLoading
    .word   pChooseSkater
    .word   pPlayer
    .word   pDifficulty
    .word   pAmateur
    .word   pPro
    .word   pInsane
    .word   pNumberOfPlayers
    .word   pThreeGolds1
    .word   pThreeGolds2
    .word   pThreeGolds3
    .word   pThreeGolds4
    .word   pThreeGolds5
    .word   pThreeMedals1
    .word   pThreeMedals2
    .word   pThreeMedals3
    .word   pThreeMedals4
    .word   pYouWinTheGold
    .word   pYouWinTheSilver
    .word   pYouWinTheBronze
    .word   pYouLose
    .word   pFirstPlace
    .word   pSecondPlace
    .word   pThirdPlace
    .word   pCompetitionStandings
    .word   pHeat
    .word   pTotal
    .word   pPlayerUpNext
    .word   pPrizeMoney
    .word   pPlayerHeatOver
    .word   pJudgesScores
    .word   pJudge
    .word   pPlayerGo
    .word   pPlayerGetReady
    .word   pScore
    .word   pLoadingLevel
    .word   pContinueCareer
    .word   pNewCareer
    .word   pLoadCareer
    .word   pName
    .word   pHometown
    .word   pAge
    .word   pBioStyle
    .word   pStance
    .word   pBioWeight
    .word   pMusic
    .word   pComplexion
    .word   pHead
    .word   pCapColor
    .word   pTorso
    .word   pLogo
    .word   pTattoo
    .word   pShirtColor
    .word   pSleeveColor
    .word   pLegs
    .word   pPantsColor
    .word   pShins
    .word   pShoes
    .word   pNoneWorn
    .word   pUnavailable
    .word   pLbs
    .word   pEnterName
    .word   pEnterHometown
    .word   pType
    .word   pSaveSkaterIntoCareer
    .word   pSureToDelete
    .word   pUnsavedSkatersWillBeLost
    .word   pDeleteSkater
    .word   pLoadingOverwrites1
    .word   pLoadingOverwrites2
    .word   pLoadingOverwrites3
    .word   pLoadingOverwrites4
    .word   pChooseASkaterToLoad
    .word   pSkater
    .word   pEmptySkaterSlot
    .word   pTwoPlayerGames
    .word   pTrickAttack
    .word   pGraffiti
    .word   pHorse
    .word   pTag
    .word   pFreeSkate
    .word   pMultiplayer
    .word   pContest
    .word   pPlayer1Controls
    .word   pPlayer2Controls
    .word   pControls
    .word   pSoundLevels
    .word   pMovies
    .word   pMemoryCardMenu
    .word   pHighScoresMenu
    .word   pTrickTips
    .word   pBackToMain
    .word   pCinematics
    .word   pGameCredits
    .word   pMusicCredits
    .word   pMatHoffmanDemo
    .word   pGapsBack
    .word   pGapChecklist
    .word   pLoadData
    .word   pLoadReplay
    .word   pGapsFound
    .word   pL1
    .word   pL2
    .word   pR1
    .word   pR2
    .word   pSpinLeft
    .word   pSpinRight
    .word   pNollie
    .word   pSwitchControl
    .word   pVibration
    .word   pAutoKick
    .word   pResetToDefaults
    .word   pFlipTricks
    .word   pGrabTricks
    .word   pGrinds
    .word   pLipTricks
    .word   pSpecials
    .word   pAvailable
    .word   pEmpty
    .word   pUnassignTrickItem
    .word   pSpendOnTrick
    .word   pCashTotal
    .word   pNextPoint
    .word   pSpendOnPoints
    .word   pStatAir
    .word   pStatHangTime
    .word   pStatOllie
    .word   pStatSpeed
    .word   pStatSpin
    .word   pStatLanding
    .word   pStatSwitch
    .word   pStatRailBalance
    .word   pStatLipBalance
    .word   pStatManuals
    .word   pEditorContinue
    .word   pTestPlay
    .word   pTest2P
    .word   pNewPark
    .word   pSetTheme
    .word   pEditorSave
    .word   pEditorLoad
    .word   pPreMadeParks
    .word   pExitEditor
    .word   pSize16By16
    .word   pSize24By24
    .word   pSize30By30
    .word   pSize30By18
    .word   pSize60By6
    .word   pPowerPlant
    .word   pIndustrial
    .word   pOutdoor
    .word   pSchool
    .word   pSaveParkBeforeQuitting
    .word   pSaveOverThisFile
    .word   pEraseCurrentPark
    .word   pGapMenu
    .word   pGapDone
    .word   pNameGap
    .word   pSetPointValue
    .word   pSetGapType
    .word   pAdjust
    .word   pAirGap
    .word   pRailGap
    .word   pManualGap
    .word   pWallrideGap
    .word   pEnterGapName
    .word   pChoosePointValueForGap
    .word   pCurrentValue
    .word   pCurrentType
    .word   pPleaseReinsert
    .word   pReinsertController1
    .word   pAdjustLeftEdge
    .word   pAdjustRightEdge
    .word   pEditorView
    .word   pEditorPiece
    .word   pEditorPlace
    .word   pEditorErase
    .word   pEditorGap
    .word   pEditorOkay
    .word   pEditorEdit
    .word   pEditorSelect
    .word   pEditorAccept
    .word   pSwitchToOtherSide
    .word   pSelectFirstPiece
    .word   pSelectSecondPiece
    .word   pPieceAlreadyInGap
    .word   pPressXToEdit
    .word   pParkIsFull
    .word   pUnlockInCareerMode
    .word   pUnlockWith
    .word   pLoose
    .word   pMedium
    .word   pTight
    .word   pSpendOnDeck
    .word   pCash
    .word   pCost
    .word   pSponsor
    .word   pTrucks
    .word   pDeck
    .word   pPlay
    .word   pMenuBack
    .word   pMemoryCard
    .word   pCantPlayCustomPark
    .word   pInCareerMode
    .word   pNeedDollars
    .word   pNeed1Medal
    .word   pNeedMedals
    .word   pToUnlockLevel
    .word   pPlayCareerMode
    .word   pViewGoals
    .word   pPaused
    .word   pContinue
    .word   pSave
    .word   pQuit
    .word   pPleaseReinsertController
    .word   pEnterCheat
    .word   pToGoBack
    .word   pToSelect
    .word   pToAccept
    .word   pLevelSelect
    .word   pSkipToRestart
    .word   pAccept
    .word   pCancel
    .word   pPressAnyButton
    .word   pReallyQuit
    .word   pCheckingCard
    .word   pInsufficientFreeBlocks
    .word   pCardHasNoFiles
    .word   pWantToFormat
    .word   pWantToOverwrite
    .word   pWantToDelete
    .word   pBlock
    .word   pEmptySlot
    .word   pSaving
    .word   pFormatting
    .word   pSaveFailed
    .word   pSaveSuccessful
    .word   pLoadFailed
    .word   pFormatFailed
    .word   pFormatComplete
    .word   pDeleteFailed
    .word   pLoadingCareerFile
    .word   pSelectFileToSave
    .word   pSelectFileToLoad
    .word   pEnterAName
    .word   pCardNotInserted
    .word   pBadCard
    .word   pBlocksNeeded
    .word   pBlocksFree
    .word   pSPickup
    .word   pKPickup
    .word   pAPickup
    .word   pTPickup
    .word   pEPickup
