#pragma once

#include <QString>
#include <QWidget>
#include <map>
#include <string>

using namespace std;

class QComboBox;
class QGroupBox;
class QLabel;
class QFormLayout;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;

class ExerciseStrategy;

enum class ExerciseKind : int;

class PracticePage : public QWidget {
public:
    explicit PracticePage(QWidget *parent = nullptr);

private:
    void selectStrategy(int row);
    void generateRandomProblem();
    void checkAnswer();
    void updateStatement();
    void updateSolution();
    void updateDifficultyHint();
    void populateDifficultyLevels();
    void syncDifficultyWithInput();
    void setSolutionVisible(bool visible);
    bool readProblem(map<string, string> &values
                    , map<string, string> &data
                    , QString &error) const;

    const ExerciseStrategy *mStrategy = nullptr;
    QListWidget *mTypes = nullptr;
    QWidget *mFormHost = nullptr;
    QFormLayout *mFormLayout = nullptr;
    QLabel *mTitle = nullptr;
    QLabel *mStatement = nullptr;
    QLabel *mFeedback = nullptr;
    QLabel *mDifficultyHint = nullptr;
    QLineEdit *mAnswer = nullptr;
    QPushButton *mRandomButton = nullptr;
    QPushButton *mCheckButton = nullptr;
    QPushButton *mSolutionButton = nullptr;
    QComboBox *mDifficulty = nullptr;
    QGroupBox *mSolutionBox = nullptr;
    QTextBrowser *mSolutionView = nullptr;
    ExerciseKind mKind{};
    int mLevel = 3;
    bool mLevelDetected = false;
    map<string, QLineEdit *> mFields;
};