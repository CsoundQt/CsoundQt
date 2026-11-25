#ifndef SELECTCOLORBUTTON_H
#define SELECTCOLORBUTTON_H

#include <QtWidgets>


class SelectColorButton : public QPushButton
{
    Q_OBJECT

public:
    SelectColorButton( QWidget* parent );
    void setEnabled(bool);
    void setColor( const QColor& color );
    const QColor& getColor();
    // Let the dialog edit the alpha channel too (for translucent overlays).
    void setAlphaEnabled(bool enabled) { m_alphaEnabled = enabled; }

public slots:
    void selectColor();

private:
    QColor color;
    bool m_alphaEnabled = false;
    void paintColor(QColor color);

protected:
    virtual void changeEvent(QEvent *event) override;
};


#endif // SELECTCOLORBUTTON_H

