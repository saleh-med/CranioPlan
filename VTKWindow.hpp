#pragma once

#include <QApplication>
#include <QMainWindow>
#include <QVTKOpenGLNativeWidget.h>
#include <QStackedWidget>


// VTK
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkVolume.h>

#include <gdcmImageReader.h>
#include <vtkColorTransferFunction.h>
#include <vtkPiecewiseFunction.h>

#include "RayMarchingWidget.h"
#include "TransferFunctionEditor.h"

#include "VolumeData.h"

class VTKWindow : public QMainWindow {
   Q_OBJECT

 public:
   explicit VTKWindow(QWidget* parent = nullptr);

   void loadData(const QString& path) ;

 protected:
   void dragEnterEvent(QDragEnterEvent* event) override;
   void dropEvent(QDropEvent* event) override;
   void GenerateNormalizedVolume(vtkSmartPointer<vtkImageData> imageData);

private:
    QVTKOpenGLNativeWidget* mVtkWidget;
    RayMarchingWidget* mRmWidget;
    QStackedWidget* mStacked;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> mRenderWindow;
    vtkSmartPointer<vtkRenderer> mRenderer;
    vtkSmartPointer<vtkVolume> mVolume;

    QWidget* mOverlay;
    std::unique_ptr<VolumeData> mVolumeData = nullptr;
    bool mNewVolumeLoaded = false;
    vtkSmartPointer<vtkColorTransferFunction> mColorFunction =
            vtkSmartPointer<vtkColorTransferFunction>::New();
    vtkSmartPointer<vtkPiecewiseFunction> mOpacityFunction =
            vtkSmartPointer<vtkPiecewiseFunction>::New();
    double mVolumeScalarRange[2] = {0,1};
    std::vector<Stop> mStops;

    void loadVolume(vtkSmartPointer<vtkImageData> imageData);

    bool getTagString(const gdcm::DataSet& ds, const std::vector<gdcm::Tag>::value_type& tag, std::string& value);
    bool getImagePosition(const gdcm::DataSet& ds, std::vector<double>& position);
    bool getInstanceNumber(const gdcm::DataSet& ds, int& instanceNumber);
    bool getInstanceUID(const gdcm::DataSet& ds, std::string& value);
    bool getImageSize(const gdcm::DataSet& ds, QSize& size);
    bool getPixelComponents(const gdcm::DataSet& ds, int& pixelComponents);
    bool getPixelBits(const gdcm::DataSet& ds, int& pixelBits);
    bool getPixelRepresentation(const gdcm::DataSet& ds, int& pixelRepresentation);
    bool getPixelSpacing(const gdcm::DataSet& ds, double& spacingX, double& spacingY, double& spacingZ);
    bool getImageOrigin(const gdcm::DataSet& ds, double origin[3]);

    void resizeEvent(QResizeEvent* event) override;

 private slots:
    void onToggleRendererToolClicked();
    void onTransferFunctionToolClicked();
    void onImportToolClicked();

};
