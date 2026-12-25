#pragma once

// Kelas dasar abstrak untuk semua data di WEDORA.
// Dipakai untuk: Vendor, ChecklistTask, TimelineEvent, Expense.
// Menunjukkan inheritance + polymorphism (tampilkan() dioverride tiap kelas).
class BaseEntity {
protected:
    int id;
public:
    explicit BaseEntity(int id) : id(id) {}
    virtual ~BaseEntity() = default;

    int getId() const { return id; }
    virtual void tampilkan() const = 0;
};
