#ifndef DELEGATES_H
#define DELEGATES_H

#include <QStyledItemDelegate>

// 性别列的编辑代理：双击单元格时弹出“男 / 女”下拉框，
// 选中值以 Qt::EditRole 写回模型，再由 QSqlTableModel 落到数据库。
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit SexDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

#endif // DELEGATES_H
