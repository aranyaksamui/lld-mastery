#include <iostream>
#include <string>
#include <memory>
#include <utility>
#include <atomic>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <cstdint>
#include <optional>


namespace SmartParking
{
    /* Layer 1: Domain Models */

    // 1 byte (8 bits) enum for vehicles
    enum class VehicleType : uint8_t
    {
        BICYCLE,
        MOTORCYCLE,
        CAR,
        TRUCK,
    };

    // 1 bytes (8 bits) enum for ticket status
    enum class TicketStatus : uint8_t { ACTIVE, PAID };

    // A parking ticket structure
    struct ParkingTicket
    {
        int ticket_id = 0;
        std::string licence_plate;
        VehicleType type = VehicleType::CAR;
        int hours_parked = 0;
        double amount_paid = 0;
        std::string pricing_used;
        TicketStatus status = TicketStatus::ACTIVE;
    };

    /* Layer 2: Swappable fee calculation (strategy pattern) */

    // Interface for Fee Strategy
    class IFeeStrategy
    {
    public:
        virtual double calculate_fee(VehicleType type, int hours) const = 0;
        virtual std::string get_name() const = 0;
        virtual ~IFeeStrategy() = default;
    };

    // Free function to get base hourly rate used in both strategies
    double get_base_hourly_fee(VehicleType type)
    {
        switch (type)
        {
            case VehicleType::BICYCLE: return 5.0;
            case VehicleType::MOTORCYCLE: return 15.0;
            case VehicleType::CAR: return 50.0;
            case VehicleType::TRUCK: return 100.0;
        }

        throw std::invalid_argument("[HOURLY_FEE_STRATEGY] No such vehicle type.");
    }

    // Concrete Strategy 1: Hourly Fee Strategy
    class HourlyFeeStrategy final : public IFeeStrategy
    {
    public:
        HourlyFeeStrategy() { std::cout << "[CREATED] Hourly Fee Strategy.\n"; };

        double calculate_fee(VehicleType type, int hours) const override
        {
            return get_base_hourly_fee(type) * hours;
        }

        std::string get_name() const override
        {
            return "Hourly";
        }

        ~HourlyFeeStrategy() override { std::cout << "[DESTROYED] Hourly Fee Strategy.\n"; }
    };

    // Concrete Strategy 2: Weekend Surge Strategy
    class WeekendSurgeStrategy final : public IFeeStrategy
    {
    private:
        double surge_multiplier;

    public:
        WeekendSurgeStrategy(double multiplier) : surge_multiplier(multiplier) 
        {
            if (surge_multiplier <= 0) throw std::invalid_argument("[WEEKEND_SURGE_MULTIPLIER] Surge multiplier must be positive.");

            std::cout << "[CREATED] Weekend Surge Strategy.\n";
        };

        double calculate_fee(VehicleType type, int hours) const override
        {
            return get_base_hourly_fee(type) * surge_multiplier * hours;
        }

        std::string get_name() const override
        {
            return "WeekendSurge";
        }

        ~WeekendSurgeStrategy() override { std::cout << "[DESTROYED] Weekend Surge Strategy.\n"; }
    };

    /* Layer 3: Repository Interface and Thread Safe Storage */

    // Ticket Repository Interface
    class ITicketRepository
    {
    public:
        virtual void save(ParkingTicket ticket) = 0;
        virtual std::optional<ParkingTicket> find_by_id(int ticket_id) const = 0;
        virtual int count_active() const = 0;
        virtual ~ITicketRepository() = default;
    };

    // Concrete Ticket Repository
    class InMemoryTicketRepository final : public ITicketRepository
    {
    private:
        std::unordered_map<int, ParkingTicket> tickets;
        mutable std::mutex mtx;

    public:
        // Default constructors automatically instantiates tickets map and the mutex (unlocked)
        InMemoryTicketRepository() { std::cout << "[CREATED] In memory ticket repo.\n"; };

        // Parameterized constructors for explict argument passing
        explicit InMemoryTicketRepository(std::unordered_map<int, ParkingTicket> ticket_repo) : tickets(std::move(ticket_repo))
        {
            std::cout << "[CREATED] In memory ticket repo.\n";
        }

        void save(ParkingTicket ticket) override
        {
            std::lock_guard<std::mutex> lock(mtx);

            int t_id = ticket.ticket_id;
            auto [it, inserted] = tickets.insert_or_assign(t_id, std::move(ticket));
            if (it != tickets.end()) std::cout << "[IN_MEMORY_TICKET_REPOSITORY] [SAVED] Ticket: " << t_id << "\n";
        }

        std::optional<ParkingTicket> find_by_id(int ticket_id) const override
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = tickets.find(ticket_id);

            if (it == tickets.end())
            {
                std::cout << "[IN_MEMORY_TICKET_REPOSITORY] Ticket with ID: " << ticket_id << " not found.\n";
                return std::nullopt;
            }

            return it->second;
        }

        int count_active() const override
        {
            std::lock_guard<std::mutex> lock(mtx);

            int count = 0;
            for (const auto& [id, ticket] : tickets)
                if (ticket.status == TicketStatus::ACTIVE) count++;

            return count;
        }

        ~InMemoryTicketRepository() override { std::cout << "[DESTROYED] In memory ticket repo.\n"; }
    };

    /* Layer 4: Service Layer */

    // The parking service
    class ParkingService
    {
    private:
        ITicketRepository& ticket_repo;
        std::unique_ptr<IFeeStrategy> fee_strategy;
        std::atomic<int> next_ticket_id{1001};
        int max_capacity;

    public:
        ParkingService(ITicketRepository& repo, std::unique_ptr<IFeeStrategy> init_strategy, int capacity) :
            ticket_repo(repo), fee_strategy(std::move(init_strategy)), max_capacity(capacity)
        {
            if (fee_strategy == nullptr) throw std::invalid_argument("[PARKING_SERVICE] Inital strategy cannot be empty.");
            
            if (max_capacity <= 0) throw std::invalid_argument("[PARKING_SERVICE] Max capacity must be positive.");

            std::cout << "[CREATED] Parking Service.\n";
        }

        void set_fee_strategy(std::unique_ptr<IFeeStrategy> new_strategy)
        {
            if (new_strategy == nullptr) throw std::invalid_argument("[PARKING_SERVICE] New strategy must be something.");

            fee_strategy = std::move(new_strategy);
        }


        ParkingTicket park_vehicle(std::string plate, VehicleType v_type)
        {
            if (plate.empty()) throw std::invalid_argument("[PARKING_SERVICE] Vehicle plate no. cannot be empty.");

            if (ticket_repo.count_active() >= max_capacity) throw std::runtime_error("[PARKING_SERVICE] Parking is full.");

            int t_id = next_ticket_id.fetch_add(1);

            ParkingTicket new_ticket;
            new_ticket.ticket_id = t_id;
            new_ticket.licence_plate = std::move(plate);
            new_ticket.type = v_type;
            new_ticket.status = TicketStatus::ACTIVE;

            ticket_repo.save(new_ticket);

            std::cout << "[PARKED] Ticket id: " << new_ticket.ticket_id << " generated for Plate no. : " << new_ticket.licence_plate << "\n";

            return new_ticket;
        }

        ParkingTicket checkout_vehicle(int ticket_id, int hours_parked)
        {
            if (hours_parked <= 0) throw std::invalid_argument("[PARKING_SERVICE] Hours parked can't be 0 or negative.");

            auto t = ticket_repo.find_by_id(ticket_id);
            
            if (!t.has_value()) throw std::runtime_error("[PARKING_SERVICE] Ticket not found.");

            if (t->status == TicketStatus::PAID) throw std::runtime_error("[PARKING_SERVICE] Ticket already paid.");

            double fees = fee_strategy->calculate_fee(t->type, hours_parked);
            
            t->hours_parked += hours_parked;
            t->amount_paid += fees;
            t->pricing_used = fee_strategy->get_name();
            t->status = TicketStatus::PAID;

            std::cout << "[CHECKOUT] Payment of: " << fees << " received against ticket: " << t->ticket_id << ". Parked for: "
                << t->hours_parked << " hours. Plate No. : " << t->licence_plate << "\n";
        
            ticket_repo.save(*t);

            return *t;
        }
    };
}

/* Layer 5: Test Driver */

int main()
{
    // The ticket repo
    SmartParking::InMemoryTicketRepository ticket_repo;

    // The parking service with 2 available slots
    SmartParking::ParkingService p_service(ticket_repo, std::make_unique<SmartParking::HourlyFeeStrategy>(), 2);

    try
    {
        // Parking 2 vehicles
        SmartParking::ParkingTicket v_1 = p_service.park_vehicle("WB-40AS2004", SmartParking::VehicleType::CAR);
        SmartParking::ParkingTicket v_2 = p_service.park_vehicle("WB-39ZX3498", SmartParking::VehicleType::TRUCK);

        // Parking a third vehicle
        try
        {
            SmartParking::ParkingTicket v_3 = p_service.park_vehicle("BR-23SX3433", SmartParking::VehicleType::MOTORCYCLE);
        }
        catch (const std::invalid_argument& e) { std::cout << e.what() << "\n"; }
        catch (const std::runtime_error& e) { std::cout << e.what() << "\n"; }

        // Checkout vehicle after 3 hours
        v_1 = p_service.checkout_vehicle(v_1.ticket_id, 3);
        std::cout << "Payment strategy used: " << v_1.pricing_used << "\n";

        // Change fee strategy at runtime and checkout vehicle 2
        p_service.set_fee_strategy(std::make_unique<SmartParking::WeekendSurgeStrategy>(1.5));

        v_2 = p_service.checkout_vehicle(v_2.ticket_id, 2);
        std::cout << "Payment strategy used: " << v_2.pricing_used << "\n";

        // Checking out vehicle 1 for the second time to verify re-checkout guard
        v_1 = p_service.checkout_vehicle(v_1.ticket_id, 2);
    }
    catch (const std::invalid_argument& e) { std::cout << e.what() << "\n"; }
    catch (const std::runtime_error& e) { std::cout << e.what() << "\n"; }

    return 0;
}