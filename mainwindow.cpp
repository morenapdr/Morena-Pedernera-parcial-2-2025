#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QString>
#include "muParser.h"
#include <QDebug>
#include <QPen>
#include <QBrush>
#include <cmath>
#include <cstdio>

//con ctrl+i bie interlineado
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->btn_plot,SIGNAL(clicked()),this,SLOT(plot()));
    connect(ui->btncompute,SIGNAL(clicked()),this,SLOT(computebtn()));
    connect (ui->valores,SIGNAL(clicked()),this, SLOT(valorest()));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::plot()
{
    FILE *f = fopen("registro_dron.dat","rb");
    if (!f) {
        qDebug() << "No pude abrir el archivo";
        return;
    }


    fseek(f, 0, SEEK_END);
    int bytes = ftell(f);
    fseek(f, 0, SEEK_SET);
    int countFloat = bytes / sizeof(float);
    int N = countFloat / 4;
    varx.resize(N);
    vary.resize(N);
    time.resize(N);
    bateria.resize(N);

    for (int j = 0; j < N; j++ ) {

        float x;
        float y;
        float t;
        float b;

        // leo el archivo
        fread(&x, sizeof(float), 1, f);
        fread(&y, sizeof(float), 1, f);
        fread(&t, sizeof(float), 1, f);
        fread(&b, sizeof(float), 1, f);

        // paso de float a double porque la grafica solo puede graficr estos
        varx[j]    = static_cast<double>(x);
        vary[j]    = static_cast<double>(y);
        time[j]    = static_cast<double>(t);
        bateria[j] = static_cast<double>(b);
    }

    fclose(f);


    ui->plotx->clearGraphs();
    ui->ploty->clearGraphs();
    ui->plotb->clearGraphs();

    //grafia de x
    ui->plotx->addGraph();
    ui->plotx->graph(0)->setData(time, varx);
    ui->plotx->rescaleAxes();
    config_grafica(ui->plotx);
    ui->plotx->replot();

    //grafica de y
    ui->ploty->addGraph();
    ui->ploty->graph(0)->setData(time, vary);
    ui->ploty->rescaleAxes();
    config_grafica(ui->ploty);
    ui->ploty->replot();

    //plot apra la bateria
    ui->plotb->addGraph();
    ui->plotb->graph(0)->setData(time, bateria);
    ui->plotb->rescaleAxes();
    config_grafica(ui->plotb);
    ui->plotb->replot();
}

void MainWindow::computebtn()
{
    int N = time.size();
    if (N < 2) {
        ui->lcdenergy->display(0);
    }

    double tmin = ui->tmin->text().toDouble();
    double tmax = ui->tmax->text().toDouble();



    // verifico que sean valores logicas
    if (tmin < time[0] || tmax > time[N-1]) {
        ui->lcdenergy->display(0);
    }

    //busco los indices
    int i_min = 0;
    int i_max =N-1;

    for (int i = 0; i < N-1; i++) {
        if (time[i] <= tmin && tmin <= time[i+1]) {
            i_min = i;
        }
        if (time[i] <= tmax && tmax <= time[i+1]) {
            i_max = i;
        }
    }

    double integral = 0.0;

    //integro
    for (int i = i_min+1; i <= i_max; i++) {
        double dt = time[i] - time[i-1];
        double b_avg = (bateria[i] + bateria[i-1]) * 0.5;
        integral = integral + dt * b_avg;
    }

    //interpolo
    {
        double t1 = time[i_min];
        double t2 = time[i_min+1];
        double aux = (tmin - t1) / (t2 - t1);
        double bmin = bateria[i_min] + aux * (bateria[i_min+1] - bateria[i_min]);

        double dt = time[i_min+1] - tmin;
        double b_avg = 0.5 * (bmin + bateria[i_min+1]);
        integral = integral + dt * b_avg;
    }

    {
        double t1 = time[i_max];
        double t2 = time[i_max+1];
        double aux = (tmax - t1) / (t2 - t1);
        double bmax = bateria[i_max] +aux* (bateria[i_max+1] - bateria[i_max]);

        double dt = tmax - time[i_max];
        double b_avg = 0.5*(bmax + bateria[i_max]);
        integral = integral +dt *b_avg;
    }

    ui->lcdenergy->display(integral);
}


void MainWindow::valorest()
{
    int N = time.size();
    double tiempo1 = ui->calc->text().toDouble();

    //me aseguro que tiempo este dentro del rango de mis datos
    if(tiempo1 <= time[0] || tiempo1 >= time[N-1]){

        //si estan fuera del rango = 0
        ui->lcdx->display(0);
        ui->lcdy->display(0);
        ui->lcdbat->display(0);
    }

    int i = 0;
    for (int k = 0; k < N-1; ++k) {
        if (tiempo1 >= time[k] && tiempo1 <= time[k+1]) {
            i = k;
        }
    }
    double t1 = time[i];
    double t2 = time[i+1];
    double fac = (tiempo1 - t1) / (t2 - t1);

    //interpolacion
    double x_val = varx[i]+ fac * (varx[i+1]- varx[i]);
    double y_val = vary[i]+ fac * (vary[i+1]- vary[i]);
    double b_val = bateria[i] + fac * (bateria[i+1] -bateria[i]);

    //muestro los valores
    ui->lcdx->display(x_val);
    ui->lcdy->display(y_val);
    ui->lcdbat->display(b_val);
}



void MainWindow::config_grafica(QCustomPlot *plot)
{
    QVector<QColor> colores = {
        Qt::red,
        Qt::blue,
        Qt::darkGreen,
        Qt::magenta,
        Qt::cyan,
        Qt::yellow,
        Qt::gray,
        Qt::darkRed,
        Qt::darkBlue,
        Qt::darkCyan
    };

    int cant = plot->graphCount();

    for (int i = 0; i < cant; i++) {

        QColor c = colores[i % colores.size()];

        QPen pen;
        pen.setColor(c);
        pen.setWidth(2);
        plot->graph(i)->setPen(pen);

        QBrush brush;
        brush.setColor(c.lighter(150));
        brush.setStyle(Qt::NoBrush);
        plot->graph(i)->setBrush(brush);
    }
}


