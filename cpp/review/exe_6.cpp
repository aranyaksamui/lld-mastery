/**
 * In memory parking system with passes and limited space
 */

#include <iostream>
#include <string>
#include <unordered_map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <functional>
#include <cstddef>

namespace CampusParking
{
    /* Layer 1: Domain Models */
    
    // Number plate info used to uniquely identify a vehicle
    struct PlateKey
    {
        std::string state_code;
        std::string plate_number;

        // Overloading the == operator
        bool operator==(const PlateKey& other) const
        {
            return (state_code == other.state_code) && (plate_number == other.plate_number);
        }
    };

    // Number plate hash functor for storing number plates in a hash map
    struct PlateKeyHash
    {
        std::size_t operator()(const PlateKey& key) const noexcept
        {
            std::size_t h1 = std::hash<std::string>{}(key.state_code);
            std::size_t h2 = std::hash<std::string>{}(key.plate_number);

            return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };

    // Parking pass to track vehicle, owner and validity
    class ParkingPass
    {
    private:
        PlateKey plate;
        std::string owner_name;
        int valid_hours;

    public:
        ParkingPass(PlateKey v_plate, std::string name, int hours) : plate(std::move(v_plate)), owner_name(std::move(name)), valid_hours(hours)
        {
            if (plate.plate_number.empty()) throw std::invalid_argument("Plate number empty.");

            if (plate.state_code.empty()) throw std::invalid_argument("State code is empty.");

            if (valid_hours < 0) throw std::invalid_argument("Hours must be >= 0.");

            std::cout << "[GENERATED] Plate: " << plate.state_code << " " << plate.plate_number << " owned by: " 
                << owner_name << " valid for: " << valid_hours << "\n";
        }

        const PlateKey& get_plate() const
        {
            return plate;
        }

        const std::string& get_owner_name() const
        {
            return owner_name;
        }

        int get_valid_hours() const
        {
            return valid_hours;
        }

        ~ParkingPass() { std::cout << "[DESTROYED] Plate: " << plate.state_code << " " << plate.plate_number << "\n"; }
    };

    /* Layer 2: In-memory storage */

    class PassRepository
    {
    private:
        std::unordered_map<PlateKey, ParkingPass, PlateKeyHash> passes;

    public:
        bool exists(const PlateKey& plate) const
        {
            return passes.find(plate) != passes.end();
        }

        void save(ParkingPass pass)
        {
            auto [it, inserted] = passes.insert_or_assign(pass.get_plate(), std::move(pass));
        }

        // Safe return either ParkingPass or nullopt avoiding undefined behaviour
        std::optional<ParkingPass> find_by_plate(const PlateKey& plate) const
        {
            if (auto it = passes.find(plate); it != passes.end())
                return it->second;
            
            return std::nullopt;
        }

        std::size_t count() const
        {
            return passes.size();
        }
    };

    /* Layer 3: Service layer */

    class ParkingService
    {
    private:
        PassRepository& repository;
        std::size_t max_capacity;

    public:
        ParkingService(PassRepository& repo, std::size_t capacity) : repository(repo), max_capacity(capacity) {}

        void register_pass(PlateKey plate, std::string owner, int hours)
        {
            if (repository.exists(plate)) throw std::runtime_error("Vehicle already has an active pass.");

            if (repository.count() >= max_capacity) throw std::runtime_error("Parking lot reached max capacity.");

            ParkingPass new_pass(std::move(plate), std::move(owner), hours);
            repository.save(std::move(new_pass));
        }

        ParkingPass verify_entry(const PlateKey& plate) const
        {
            auto pass_opt = repository.find_by_plate(plate);
            if (!pass_opt.has_value()) 
                throw std::runtime_error("Access denied! No valid pass found for vehicle: " + plate.state_code + " "  + plate.plate_number);
            
            return *pass_opt;
        }
    };
}

/* Layer 4: Driver Code */

int main()
{
    // One time service and repo initialization
    CampusParking::PassRepository parking_repo;
    CampusParking::ParkingService parking_service(parking_repo, 2);

    try
    {
        CampusParking::PlateKey key1 = {"WB", "06-A-1111"};
        CampusParking::PlateKey key2 = {"KA", "05-B-2222"};

        parking_service.register_pass(key1, "Aranyak", 8);
        parking_service.register_pass(key2, "Kuntal", 4);

        CampusParking::ParkingPass pass = parking_service.verify_entry(key1);
        std::cout << pass.get_owner_name() << "\n";
        std::cout << pass.get_valid_hours() << "\n";

        parking_service.register_pass({"", "03-C-4444"}, "Ghost", 3);
        parking_service.register_pass({"WB", "06-A-1111"}, "Aranyak", 8);
        parking_service.register_pass({"MH", "08-D-3333"}, "Rohan", 9);
    }
    catch(const std::invalid_argument& e) { std::cout << e.what() << "\n"; }
    catch(const std::runtime_error& e) { std::cout << e.what() << "\n"; }

    return 0;
}