// Career screens between a run and the end-of-level menu: a part of the switch
// on Status in Front_Update, which includes this file.
//
// The calls of Front_NewThing pass __LINE__, and the game holds those numbers,
// which start again in this file, so each call stands on its original line.
// Blank runs stand where the original file had lines that left no code.


























































// The level's goals, with the cash of those reached in this run counted up
// one after the other and the skater's career total below. The first press
// finishes the count, the next goes on to the save question.
case STATUS_DISPLAYGOALS:
{
    static Uint32 Goals_Time;
    static Sint32 Goals_Mode;
    static Uint32 TotalingSound;
    static Uint8 Played_Perfect[NUMLEVELGOALS];
    static char LevelGoals[32];
    static char GoalValues[NUMLEVELGOALS][8];
    static char CareerTotal[12];

    // A goal of this run swells as it is counted, and its color pulses every twenty blanks.
    enum { GoalSwellTime = 10, GoalPulseTime = 10, GoalTextScale = 192 };

    // Frames that the screen has to be seen before it can be left.
    enum { NO_ZIP_TIME = 30 };

    if (Front_FirstTime)
    {
        Front_FirstTime = 0;
        Goals_Mode = 0;
        Pad[0].X.Triggered = 0;
        TotalingSound = 0;
        Goals_Time = Vblanks;
        for (Sint32 j = 0; j < NUMLEVELGOALS; j++)
        {
            Played_Perfect[j] = 0;
        }
    }

    sprintf(LevelGoals, GameText.pLevelGoalsOf, Levels[GLevel].pLevelName);
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetScale(255);
    Mess_SetRGB(128, 128, 0, 0);
    Mess_DrawText(256, 25, LevelGoals, 0);

    Sint32 Earnings = Career_GetCharacterProgress(GSkater[0]->mSkaterType)->CareerEarnings;
    Sint32 i;
    for (i = 0; i < NUMLEVELGOALS; i++)
    {
        Sint32 Cash = Levels[GLevel].Goal[i].Value;
        Sint32 Start = i * GOAL_DELAY_BETWEEN_LINES + GOAL_DELAY_BETWEEN_LINES;
        Sint32 Time = Vblanks - Goals_Time;
        Time = Start - Time;
        if (Career_JustGot(i))
        {
            if (Time < 0)
            {
                if (Time > -MONEY_COUNTUP_TIME)
                {
                    Sint32 Counted = Cash * -Time / MONEY_COUNTUP_TIME;
                    Earnings -= Cash - Counted;
                    Cash = Counted;
                    if (TotalingSound == 0)
                    {
                        TotalingSound = SFX_PlayX(SND_COUNTING_CASH, NormalSoundVolume, 0);
                    }
                }
                else if (TotalingSound != 0)
                {
                    SFX_Stop(TotalingSound);
                    SFX_PlayX(SND_COLLECT56, NormalSoundVolume, 0);
                    TotalingSound = 0;
                }
                Time = 0;
            }
            else
            {
                Earnings -= Cash;
                Cash = 0;
            }
        }

        if (Time < GOAL_DELAY_BETWEEN_LINES)
        {
            Mess_SetRGB(96, 32, 32, 0);
            Mess_SetScale(GoalTextScale);
            if (Career_Got(i))
            {
                if (Career_JustGot(i))
                {
                    if (Played_Perfect[i] == 0)
                    {
                        SFX_PlayX(SND_GOAL_REACHED, NormalSoundVolume, 0);
                        Played_Perfect[i] = 1;
                    }
                    Mess_SetScale((GoalSwellTime - Abs(GoalSwellTime - Time)) * 16 + GoalTextScale);
                    Sint32 Pulse = Vblanks % (2 * GoalPulseTime);
                    Pulse = GoalPulseTime - Abs(GoalPulseTime - Pulse);
                    Mess_SetRGB(128 - Pulse * 6, 128, 128 + Pulse * 3, 0);
                }
                else
                {
                    Mess_SetRGB(64, 64, 64, 0);
                }
            }
            Mess_SetTextJustify(LEFTJUSTIFY);
            Mess_DrawText(30, i * 15 + 45, Levels[GLevel].Goal[i].pLongDescription, 0);
            if (Career_JustGot(i))
            {
                sprintf(GoalValues[i], "$%d", Cash);
            }
            else if (Career_Got(i))
            {
                sprintf(GoalValues[i], GameText.pDone);
            }
            else
            {
                sprintf(GoalValues[i], "$%d", Cash);
            }
            Mess_SetTextJustify(RIGHTJUSTIFY);
            Mess_DrawText(482, i * 15 + 45, GoalValues[i], 0);
        }
    }

    Mess_SetRGB(128, 128, 128, 0);
    Mess_SetScale(255);
    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_DrawText(30, i * 15 + 53, GameText.pCareerTotal, 0);
    sprintf(CareerTotal, "$%d", Earnings);
    Mess_SetTextJustify(RIGHTJUSTIFY);
    Mess_DrawText(482, i * 15 + 53, CareerTotal, 0);

    if (Vblanks - Goals_Time > TOTAL_GOALS_TIME)
    {
        Front_PrintCentredPrompt(GameText.pContinue);
        Goals_Time = Vblanks - (TOTAL_GOALS_TIME + 1);
    }
    else if (Activated != 0)
    {
        Activated = 0;
        Goals_Time = Vblanks - (TOTAL_GOALS_TIME + 1);
    }

    if (Front_OnTime > NO_ZIP_TIME)
    {
        if (Activated != 0)
        {
            SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
            if (!Front_ShowUnlocked(STATUS_TAPESAVE))
            {
                Front_NewThing(__LINE__, STATUS_TAPESAVE);
            }
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
        }
    }
    else
    {
        Front_OnTime++;
        Activated = 0;
    }
    break;
}

















// A level that has just opened, with an offer to go there.
case STATUS_NEWLEVEL:
case STATUS_CHOPPERDROPUNLOCKED:
case STATUS_SKATEHEAVENUNLOCKED:
{
    static Uint32 NewLevelTime;
    static char Name[48];

    if (Front_FirstTime)
    {
        Front_FirstTime = 0;
        NewLevelTime = Vblanks;
        SFX_PlayX(SND_UNLOCKED, NormalSoundVolume, 0);
        pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pNo));
    }

    Sint32 Level;
    if (Status == STATUS_NEWLEVEL)
    {
        Level = Career_HighestOpenLevel(GAME_CAREER);
    }
    else if (Status == STATUS_CHOPPERDROPUNLOCKED)
    {
        Level = LEVEL_CHOPPER_DROP;
    }
    else
    {
        Level = LEVEL_SKATE_HEAVEN;
    }

    Sint32 Time = Vblanks - NewLevelTime;
    Sint32 Line = 0;
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_OVERSIZE_SCALE);
        Mess_SetRGB(128, 128, 128, 0);
        Mess_DrawText(256, Line * 25 + 40, GameText.pCongratulations, 0);
    }
    Line++;
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
        Mess_DrawText(256, Line * 25 + 40, GameText.pYouOpenedALevel, 0);
    }
    Line++;
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        sprintf(Name, "%s, %s", Levels[Level].pLevelName, Levels[Level].pCityName);
        Mess_SetRGB(128, 128, 0, 0);
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
        Mess_DrawText(256, Line * 25 + 40, Name, 0);
    }
    Line++;
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        Mess_SetRGB(128, 128, 128, 0);
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
        Mess_DrawText(256, Line * 25 + 40, GameText.pGoThereNow, 0);
        pYesNoMenu->mY = Line * 25 + 80;
        pYesNoMenu->Update();
        pYesNoMenu->Display();
    }

    if (Time < Line * GOAL_DELAY_BETWEEN_LINES)
    {
        if (Activated != 0)
        {
            NewLevelTime = Vblanks - Line * GOAL_DELAY_BETWEEN_LINES;
        }
        Activated = 0;
    }
    else
    {
        Front_PrintCentredPrompt(GameText.pContinue);
    }

    if (Activated != 0 || GoBack != 0)
    {
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        if (GoBack == 0 && pYesNoMenu->ChoiceIs(GameText.pYes))
        {
            FrontEnd2_SelectedLevel = Level;
            gSelectedLevelSave = Level;
            StartScreen = START_LEVEL;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
        }
        else
        {

            if (Competition_InCompetition())
            {
                if (!Front_ShowUnlocked(STATUS_MEDALSAVE)) Front_NewThing(__LINE__, STATUS_MEDALSAVE);
            }

            else
            {
                if (!Front_ShowUnlocked(STATUS_TAPESAVE)) Front_NewThing(__LINE__, STATUS_TAPESAVE);
            }
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
        }
    }
    break;
}

// Every gap found, or a cheat unlocked by finishing the career.
case STATUS_CHEATUNLOCKED:
case STATUS_ALLGAPSFOUND:
{
    static Sint32 Cheat;
    static Sint32 FirstCheat;
    static Uint32 NewLevelTime;
    static char Name[40];

    Career_GameClearAtStart = 1;
    if (Front_FirstTime)
    {
        Front_FirstTime = 0;
        NewLevelTime = Vblanks;
        if (Status == STATUS_CHEATUNLOCKED)
        {
            FirstCheat = 0;
            if (Career_CountUnlockedCheats() == 0)
            {
                FirstCheat = 1;
            }
            Cheat = Career_NewCheat();
            Career_UnlockCheat(Cheat, FrontEnd2_SkaterManager.GetSkaterID());
            SFX_PlayX(SND_UNLOCKED, NormalSoundVolume, 0);
        }
    }

    char *pLine[10];
    Sint32 NumLines = 0;
    Sint32 CheatLine = -1;
    Sint32 Time = Vblanks - NewLevelTime;
    if (Status == STATUS_ALLGAPSFOUND)
    {
        pLine[NumLines++] = GameText.pUnbelievable;
        pLine[NumLines++] = GameText.pYouveFoundEveryGap;
        pLine[NumLines++] = GameText.pYouShouldWorkAtNeversoft;
        pLine[NumLines++] = GameText.pYouveUnlocked;
        pLine[NumLines++] = GameText.pPrivateCarrera;
    }
    else
    {
        pLine[NumLines++] = GameText.pAwesomeJob;
        pLine[NumLines++] = GameText.pYouveCleanedOutCareerMode;
        if (FirstCheat)
        {
            pLine[NumLines++] = GameText.pCheatMenuNowActive;
        }
        sprintf(Name, "%s %s", Career_CheatName(Cheat), GameText.pCheatAvailable);
        CheatLine = NumLines;
        switch (Cheat)
        {
        case CHEAT_MCSQUEEB: pLine[NumLines++] = GameText.pYouGet80sTony; break;
        case CHEAT_SPIDERMAN: pLine[NumLines++] = GameText.pSpiderManHasArrived; break;
        case CHEAT_OFFICER_DICK: pLine[NumLines++] = GameText.pYouGetOfficerDick; break;
        default: pLine[NumLines++] = Name; break;
        }
        pLine[NumLines++] = GameText.pBeatTheGameWithOther;
        pLine[NumLines++] = GameText.pCharactersToUnlock;
        pLine[NumLines++] = GameText.pAdditionalCheats;
    }

    Sint32 i;
    for (i = 0; i < NumLines; i++)
    {
        if (Time > i * GOAL_DELAY_BETWEEN_LINES)
        {
            Mess_SetTextJustify(CENTREJUSTIFY);
            Sint32 Scale = i == 0 ? ZOOM_OVERSIZE_SCALE : ZOOM_FULLSIZE_SCALE;
            Mess_SetScale(Scale + Utils_Pulse(Time - i * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE));
            Mess_SetRGB(128, 128, 128, 0);
            if (CheatLine == i)
            {
                Mess_SetRGB(128, 128, 0, 0);
            }
            Mess_DrawText(256, i * 25 + 40, pLine[i], 0);
            Mess_SetRGB(128, 128, 128, 0);
        }
    }

    if (Time < i * GOAL_DELAY_BETWEEN_LINES)
    {
        if (Activated != 0)
        {
            NewLevelTime = Vblanks - i * GOAL_DELAY_BETWEEN_LINES;
        }
        Activated = 0;
    }
    else
    {
        Front_PrintCentredPrompt(GameText.pContinue);
    }

    if (Activated != 0 || GoBack != 0)
    {
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        Front_LeaveUnlockScreen();
    }
    break;
}


































// A reminder of the cash there is to spend, or a tip on what it buys, with
// an offer to go to the store.
case STATUS_SPENDCASH:
{
    static Uint32 NewLevelTime;

    if (Front_FirstTime)
    {
        Front_FirstTime = 0;
        NewLevelTime = Vblanks;
    }

    Career_HighestOpenLevel(GAME_CAREER); // Nothing uses the answer.
    Sint32 Time = Vblanks - NewLevelTime;
    Sint32 Line = 0;
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_OVERSIZE_SCALE);
        Mess_SetRGB(128, 128, 128, 0);
        if (GCareer.Unlocked & UNLOCKED_SPEND_TIP)
        {
            Mess_DrawText(256, Line * 25 + 40, GameText.pTip, 0);
        }
        else
        {
            Mess_DrawText(256, Line * 25 + 40, GameText.pRemember, 0);
        }
    }
    Line++;
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES)
    {
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
        if (GCareer.Unlocked & UNLOCKED_SPEND_TIP)
        {
            Mess_DrawText(256, Line++ * 25 + 40, GameText.pTipBuyStatsAndDecks, 0);
            Mess_DrawText(256, Line++ * 25 + 40, GameText.pTipImproveYourSkills, 0);
            Mess_DrawText(256, Line * 25 + 40, GameText.pTipBlank, 0);
        }
        else
        {
            Mess_DrawText(256, Line++ * 25 + 40, GameText.pYouCanSpendYour, 0);
            Mess_DrawText(256, Line++ * 25 + 40, GameText.pEarningsOnNew, 0);
            Mess_DrawText(256, Line * 25 + 40, GameText.pStatsTricksAndDecks, 0);
        }
    }
    Line++;
    if (Time > Line * GOAL_DELAY_BETWEEN_LINES + GOAL_DELAY_BEFORE_QUESTION)
    {
        Mess_SetRGB(128, 128, 128, 0);
        Mess_SetScale(Utils_Pulse(Time - Line * GOAL_DELAY_BETWEEN_LINES, PULSE_TIME, PULSE_SIZE) + ZOOM_FULLSIZE_SCALE);
        if (GCareer.Unlocked & UNLOCKED_SPEND_TIP)
        {
            Mess_DrawText(256, Line * 25 + 40, GameText.pTipDoThisNow, 0);
        }
        else
        {
            Mess_DrawText(256, Line * 25 + 40, GameText.pSpendNow, 0);
        }
        pYesNoMenu->mY = Line * 25 + 80;
        pYesNoMenu->Update();
        pYesNoMenu->Display();
    }

    if (Time < Line * GOAL_DELAY_BETWEEN_LINES + GOAL_DELAY_BEFORE_QUESTION)
    {
        if (Activated != 0)
        {
            NewLevelTime = Vblanks - Line * GOAL_DELAY_BETWEEN_LINES;
        }
        Activated = 0;
    }
    else
    {
        Front_PrintCentredPrompt(GameText.pContinue);
    }

    // Going back while "Yes" is chosen opens the store too.
    if (Activated != 0 || GoBack != 0)
    {
        SFX_PlayX(SFX_SELECT, NormalSoundVolume, 0);
        if (pYesNoMenu->ChoiceIs(GameText.pYes))
        {
            StartScreen = START_EQUIPMENT;
            Front_NewThing(__LINE__, STATUS_ENDLEVELFADESCREEN);
        }
        else
        {
            if (Competition_InCompetition())
                Front_NewThing(__LINE__, STATUS_MEDALSAVE);
            else
                Front_NewThing(__LINE__, STATUS_TAPESAVE);
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
        }
    }
    break;
}
