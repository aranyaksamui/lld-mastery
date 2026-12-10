#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <utility>

namespace FamilyLife
{
    // Pet class for borrowing only
    class Pet
    {
    private:
        std::string name;
        std::string species;
    
    public:
        // Public constructor
        Pet(std::string pet_name, std::string pet_species) 
            : name(std::move(pet_name)), species(std::move(pet_species)) 
        {
            std::cout << "[BORN] Pet " << name << " (species: " << species << ") \n";
        }

        // Read only getter for name (returning as reference (lvalue) to avoid copying and allocating brand new memory)
        const std::string& get_name() const { return name; }

        // Read only getter for species (returning as reference (lvalue) to avoid copying and allocating brand new memory)
        const std::string& get_species() const { return species; }

        // Public destructor
        ~Pet() { std::cout << "[DIED] Pet " << name << "\n"; }
    };

    // Free function (pass the pet as standard reference and not a smart pointer as this function has nothing to do with ownership handling)
    void FeedPet(const Pet& pet)
    {
        std::cout << "Feeding " << pet.get_name() << " the " << pet.get_species() << "\n";
    }


    // Family Home class shared by other objects
    class FamilyHome
    {
    private:
        std::string address;

    public:
        // Public constructor
        FamilyHome(std::string addr) : address(std::move(addr)) 
        {
            std::cout << "[BUILT] Home at: " << address << "\n";
        }
        
        // Read only getter for address (returning as reference (lvalue) to avoid copying and allocating brand new memory)
        const std::string& get_address() const { return address; }

        // Public destructor
        ~FamilyHome() { std::cout << "[DESTROYED] Home at: " << address << "\n"; }
    };

    // Forward reference of Child class
    class Child;

    // Parent class that co-owns the home
    class Parent
    {
    private:
        std::string name;
        std::shared_ptr<FamilyHome> home;
        std::shared_ptr<Child> child;

    public:
        // Public constructor
        Parent(std::string parent_name, std::shared_ptr<FamilyHome> shared_home)
            : name(std::move(parent_name)), home(std::move(shared_home)) 
        {
            std::cout << "[+] Parent " << name << " created\n";
        }

        // Store partial owner ship of the child
        void set_child(std::shared_ptr<Child> c) { child = std::move(c); }

        // Read only getter for the parent name
        const std::string& get_name() const { return name; }

        // Public destructor
        ~Parent() { std::cout << "[-] Parent " << name << " destroyed\n"; }
    };

    // Child class co-owns the home
    class Child
    {
    private:
        std::string name;
        std::shared_ptr<FamilyHome> home;
        std::weak_ptr<Parent> parent;

    public:
        // Public constructor
        Child(std::string child_name, std::shared_ptr<FamilyHome> shared_home)
            : name(std::move(child_name)), home(std::move(shared_home)) 
        {
            std::cout << "[+] Child " << name << " created\n";
        }

        // Store weak ownership of the parent
        void set_parent(std::weak_ptr<Parent> p) { parent = std::move(p); }

        // Temporarily convert weak parent reference to strong shared reference and call it's functions
        void call_parent() const
        {
            if (auto p = parent.lock())
                std::cout << name << " calls parent: " << p->get_name() << " at " << home->get_address() << "\n";
            else
                std::cout << name << " tried to call parent, but parent is dead\n";
        }

        ~Child() { std::cout << "[-] Child " << name << " destroyed\n"; }
    };
}

int main()
{
    // Create a pet object
    std::unique_ptr<FamilyLife::Pet> dog1 = std::make_unique<FamilyLife::Pet>("Bruno", "Dog");

    // Free function (no ownership)) to feed pet (dereference the pointer first)
    FamilyLife::FeedPet(*dog1);
    
    // Transfer ownership (unique_ptr move is allowed)
    std::unique_ptr<FamilyLife::Pet> adopted_dog = std::move(dog1);
    if (dog1 == nullptr) std::cout << adopted_dog->get_name() << " is adopted and ownership is transferred\n";

    {
        // Create a shared house (Shared by mom and kid)
        auto house = std::make_shared<FamilyLife::FamilyHome>("742 Evergreen SimsLand");
        auto mom = std::make_shared<FamilyLife::Parent>("Alice", house);
        auto kid = std::make_shared<FamilyLife::Child>("Bob", house);

        std::cout << "House ownership count: " << house.use_count() << "\n";
        // Set shared strong child for mom
        mom->set_child(kid);
        // Set weak shared reference of child for mom
        kid->set_parent(mom);
        // If parent present then work with it or if it is null do not use it
        kid->call_parent();
    }

    return 0;
}