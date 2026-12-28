# ui/title

The title sequence: logos, language select, opening, the title screen and its pages (incl. the Wi-Fi start page), and the credits (Staffroll)

Notes: docs/systems/title-and-opening.md and docs/systems/main-loop-and-scenes.md.

Files ([how to read the list](../../README.md#original-files)):

- [`10thLogo.cpp`](10thLogo.cpp) — Title screen: the 10th-anniversary logo page
- [`language_back.cpp`](language_back.cpp) \* — The background of the language-select page (LanguageBack): the sky, the two sprites and the five language labels
- [`LanguageButton.cpp`](LanguageButton.cpp) — Title: the yes/no buttons of the language confirmation
- [`LanguageLabel.cpp`](LanguageLabel.cpp) — Title: the language choices
- [`LanguageMain.cpp`](LanguageMain.cpp) — Title: the language-select page
- [`LanguageWindow.cpp`](LanguageWindow.cpp) — Title: the language confirmation window
- [`LicenseLogo.cpp`](LicenseLogo.cpp) — Title: the license logo page (title_up_license)
- [`MMVLogo.cpp`](MMVLogo.cpp) — Title: the Marvelous logo page
- [`NATLogo.cpp`](NATLogo.cpp) — Title: the Natsume logo page (assets Title_Nat.bin, title_up_NatLogo)
- [`OpeningScreen.cpp`](OpeningScreen.cpp) — The opening screen
- [`Staffroll.cpp`](Staffroll.cpp) — The credits
- [`title_fade.cpp`](title_fade.cpp) \* — TitleFade, one fade-in of the title's cells and their shadows
- [`title_logo.cpp`](title_logo.cpp) \* — The title screen's upper screen, TitleLogo: the sky, the logo that slides up over it and the copyright lines
- [`title_scene.cpp`](title_scene.cpp) \* — The title screen's world scene and its page object
- [`TitleBack.cpp`](TitleBack.cpp) — Title screen: background, logo and menu labels
- [`TitleLabel.cpp`](TitleLabel.cpp) — Title screen: the New Game, Continue and Wi-Fi labels
- [`TitleMain.cpp`](TitleMain.cpp) — Title screen: the main page
- [`WifiInit.cpp`](WifiInit.cpp) — Title: the Wi-Fi start page (checks Nintendo WFC user data)

\* our name for it: the original file's is unknown.
