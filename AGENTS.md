# Pocket Table changes

- Add or extend a regression test for every behavior or visual change, including small fixes. Map each change to its test in the pull request.
- Exercise game UI through the ROM in the emulator. Keep the browser harness for manual testing only. For state that persists across hands or rounds, test the next hand or round as well.
- For a visual change, assert the intended pixels, layout or animation in addition to reviewing and refreshing the affected reference frames. Check both suit styles and both games when changing shared code.
- Follow TESTING.md and run the relevant checks before submitting. Merge only after the required GitHub checks pass.
