#include <iostream>
#include <random>
#include <chrono>
#include <thread>
#include <utility>
#include "TrafficLight.h"

/* Implementation of class "MessageQueue" */

/*
    receive will: 
    - Acquire the mutex 
    - Check if the queue contains any messages using a predicate 
    - If the queue is empty, release the mutex & wait on the condition variable 
    - When the condition variable wakes it up, reacquire the mutex and reevaluate the predicate 
    - Extract a message from the queue 
    - Return the message and release the mutex via RAII 
*/
template<typename T> 
T MessageQueue<T>::receive() 
{
    // FP.5a : The method 'receive' should use std::unique_lock<std::mutex> and _condition.wait() 
    // to wait for and receive new messages and pull them from the queue using move semantics. 
    // The received object should then be returned by the receive function.

    // Construct a unique_lock object called 'lock', which acquires the _mutex 
    std::unique_lock<std::mutex> lock(_mutex); 

    // Using the condition variable, evaluate the predicate. 
    // If the queue is empty, wait() releases the mutex
    // Upon waking, will reacquire the mutex and check predicate. If queue is not empty, will proceed. 
    // .wait() accepts 2 arguments: 
    //  1. lock - the std::unique_lock object
    //  2. [this]{ return ... } - The lambda function representing the predicate which is checked before waiting and after each wakeup, while holding mutex
    _condition.wait(lock, [this]{
        return !_queue.empty();
    });

    // Move the message from the front of the queue 
    T extractedMessage = std::move(_queue.front()); 

    // Pop the message from the queue. Items are inserted via 'push_back()' in send(). 
    // Implements FIFO  
    _queue.pop_front(); 

    return extractedMessage; 
    // Mutex is released once goes out of scope and returns 
}

// 'send()' is the producer. 'receive()' is the consumer. 
template <typename T> 
void MessageQueue<T>::send(T&& messageToSend)
{
    // FP.4a : The method 'send' should use the mechanisms std::lock_guard<std::mutex> 
    // as well as _condition.notify_one() to add a new message to the queue and afterwards send a notification
    
    {
        // Acquire mutex using lock_guard. Prevent other threads from using the same mutex to modifying the shared queue 
        std::lock_guard<std::mutex> lock(_mutex); 

        // Move the argument message to the back of the queue 
        _queue.push_back(std::move(messageToSend));
        
        // At the end of scope, mutex is automatically released via RAII
    }
    
    // Notify one waiting consumer thread via condition variable 
    // Consumer will acquire the mutex and evaluate predicate function before proceeding. 
    _condition.notify_one(); 
}

/* Implementation of class "TrafficLight" */

TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::red;
}

void TrafficLight::waitForGreen()
{
    // FP.5b : add the implementation of the method waitForGreen, in which an infinite while-loop 
    // runs and repeatedly calls the receive function on the message queue. 
    // Once it receives TrafficLightPhase::green, the method returns.

    while (true) {

        // Retrieve the phase from the MessageQueue 
        // Note: The 'receive()' function blocks and waits for an event via condition variable
        //       If the queue is empty, receive() blocks this calling thread  
        TrafficLightPhase receivedPhase = _messageQueue.receive(); 

        if (receivedPhase == TrafficLightPhase::green) {
            return; 
        }

        // Otherwise, repeat the loop and process the next message 
    }
}

void TrafficLight::simulate()
{
    // TODO: FP.2b : Finally, the private method „cycleThroughPhases“ should be started in a thread when the public method „simulate“ is called. 
    // To do this, use the thread queue in the base class. 

    // cycleThroughPhases() has an infinite loop and must be called via a seperate thread. Else will be blocked forever 
    // Create a thread, launch `cycleThroughPhases()` and store the thread in the vector `threads`. 
    // TrafficLight inherits from TrafficObject class, which contains a protected `threads` object, which is a vector of threads objects.  

    // Access the inherited thread vector.

    // Construct a new std::thread inside the vector.
    // Pass a function pointer and `this` to the thread constructor 
    // Construct the thread directly into the vector via `emplace_back`
    threads.emplace_back(&TrafficLight::cycleThroughPhases, this); // Use `emplace_back` over `push_back` due to efficiency

}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    return _currentPhase;
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{
    // TODO: FP.2a : Implement the function with an infinite loop that measures the time between two loop cycles 
    // and toggles the current phase of the traffic light between red and green and sends an update method 
    // to the message queue using move semantics. The cycle duration should be a random value between 4 and 6 seconds. 
    // Also, the while-loop should use std::this_thread::sleep_for to wait 1ms between two cycles. 

    // Record the time at which the cycle starts
    auto lastUpdate = std::chrono::steady_clock::now();

    // Generate a random cycle duration between 4 and 6 seconds (in miliseconds)
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(4000, 6000); // Define the ranges as 4000 - 6000 ms = 4 - 6 s 
    int random_cycle_duration = distribution(generator); // Unit is in ms

    // Start of infinite loop 
    while (true)
    {
        // Get the current time
        auto now = std::chrono::steady_clock::now();

        // Calculate elapsed time to ms
        auto elapsed = now - lastUpdate;
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

        // Check if sufficient time has passed to trigger phase change 
        if (elapsed_ms >= random_cycle_duration) {

            // NTS: Potential data race between getCurrentPhase() and cycleThroughPhases()
            // Toggle traffic light phase 
            if (_currentPhase == TrafficLightPhase::green) {
                _currentPhase = TrafficLightPhase::red; 
            } else if (_currentPhase == TrafficLightPhase::red){
                _currentPhase = TrafficLightPhase::green; 
            }

            // Publish the phase to the message queue using move semantics
            // .send() handles mutex acquisition, queue insertion, mutex release and condition variable notification 
            TrafficLightPhase phaseToSend = _currentPhase;
            _messageQueue.send(std::move(phaseToSend));

            // Reset timer after phase change
            lastUpdate = std::chrono::steady_clock::now();

            // Generate a new random duration 
            random_cycle_duration = distribution(generator);

        }

        // Wait 1ms between 2 cycles for periodic polling 
        // Will poll for the time duration to trigger a traffic light phase change 
        // Sleep for 1ms between loop iterations to avoid busy-waiting.
        // Periodically check whether the current phase duration has elapsed.
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1)
        );
    }

}
