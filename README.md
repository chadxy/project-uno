# Project Uno

Project Uno is an open-source scratch workspace for small prototypes and reproducible experiments, including Drift for Windows and Linux. Each experiment lives in its own directory so you can revisit a result without reconstructing the setup from Git history.

## Featured experiment

[Drift 0.1.1](experiments/drift/README.md) is an offline wallpaper studio for Windows and Linux with animated landscapes, shuffled photo playlists and static backgrounds. [Download Drift](https://github.com/chadxy/project-uno/releases) or check the [Drift changelog](experiments/drift/CHANGELOG.md) for fixes to photo rotation and live wallpaper recovery.

There is no shared runtime or build step. Choose tools per experiment and keep dependencies, sample inputs, and instructions alongside the code.

## Start an experiment

From an up-to-date main branch, replace `csv-parsing` with a short name for your idea.

```sh
git switch -c experiment/csv-parsing
mkdir experiments/csv-parsing
cp experiments/TEMPLATE.md experiments/csv-parsing/README.md
```

Write down the question before you start. Add the smallest example that answers it, then run the documented steps from a clean checkout. Record surprising results and failed approaches too.

## Save the result

```sh
git add experiments/csv-parsing
git diff --cached
git commit -m "Compare CSV parsing with quoted delimiters"
git push -u origin HEAD
```

Open a pull request explaining what you learned. Merge useful examples into `main` and close abandoned trials with a short explanation. Move projects that need independent releases into their own repositories.

Use synthetic data. Keep credentials, private inputs, and generated output out of commits. Use `scratch/` for local files and `.env.example` for placeholder settings.

## Feedback and contributions

[Report a bug or suggest a feature](https://github.com/chadxy/project-uno/issues/new/choose). The [contribution guide](CONTRIBUTING.md) explains what to include, how reviews work and what to keep private.

## License

Project Uno's original code, artwork and documentation, including Drift, are available under the [MIT License](LICENSE). You may use, modify and redistribute them, including commercially, with the copyright and permission notice. [Third-party components](THIRD_PARTY.md) retain their own terms.
