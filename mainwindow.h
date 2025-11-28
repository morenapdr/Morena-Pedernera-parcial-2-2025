#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include "qcustomplot.h"      // para QCustomPlot

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void plot();
    void computebtn();
    void valorest();

private:
    Ui::MainWindow *ui;


private:
    QVector<double> varx;
    QVector<double> vary;
    QVector<double> time;
    QVector<double> bateria;


    void config_grafica(QCustomPlot *plot);
};

#endif // MAINWINDOW_H

