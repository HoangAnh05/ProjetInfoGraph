#include "./../../include/dynamics/SpringForceField.hpp"

SpringForceField::SpringForceField(const ParticlePtr p1, const ParticlePtr p2, float stiffness, float equilibriumLength, float damping) :
    m_p1(p1),
    m_p2(p2),
    m_stiffness(stiffness),
    m_equilibriumLength(equilibriumLength),
    m_damping(damping)
{}

void SpringForceField::do_addForce()
{
    //TODO: Implement a damped spring
    //Functions to use:
    //glm::length( vec3 ): Return the length of a vector
    //glm::normalize( vec3 ): Return the normalization of a vector
    //Particle::getVelocity(), Particle::getForce(), Particle::setForce()
    //Nb:   Compute force ONLY IF the displacement length is above std::numeric_limits<float>::epsilon()
    //      Otherwise the computation is useless
    glm::vec3 p1_pos = m_p1->getPosition();
    glm::vec3 p2_pos = m_p2->getPosition();

    
    


    //Compute displacement vector
    glm::vec3 displacement = p2_pos - p1_pos;
    //Compute displacement length
    float displacementLength = glm::length(displacement);
    

    //Compute spring force corresponding to the displacement 
    //If the displacement is measurable by the computer (otherwise no force)\float displacementLength = glm::length(displacement);
    if (displacementLength <= std::numeric_limits<float>::epsilon()) {
        return; // No force applied if the displacement is too small
    }else{
        
        //Compute spring force magnitude
        float springForceMagnitude = -m_stiffness * (displacementLength - m_equilibriumLength);
        //Compute spring force direction
        glm::vec3 springForceDirection = glm::normalize(displacement);
        //Compute spring force vector
        glm::vec3 springForce = springForceMagnitude * springForceDirection;

        //Compute relative velocity of the two particles
        glm::vec3 relativeVelocity = m_p2->getVelocity() - m_p1->getVelocity();
        //Compute damping force magnitude
        float dampingForceMagnitude = -m_damping * glm::dot(relativeVelocity, springForceDirection);
        //Compute damping force vector
        glm::vec3 dampingForce = dampingForceMagnitude * springForceDirection;

        //Total force applied to particle 1 is the sum of spring and damping forces
        glm::vec3 totalForceOnP2 = springForce + dampingForce;
        //Total force applied to particle 2 is the opposite of the total force on particle 1
        glm::vec3 totalForceOnP1 = -totalForceOnP2;

        //Apply forces to particles
        m_p1->setForce(m_p1->getForce() + totalForceOnP1);
        m_p2->setForce(m_p2->getForce() + totalForceOnP2);
    }
}

ParticlePtr SpringForceField::getParticle1() const
{
    return m_p1;
}

ParticlePtr SpringForceField::getParticle2() const
{
    return m_p2;
}
