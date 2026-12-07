#include "./../../include/dynamics/ParticlePlaneCollision.hpp"

ParticlePlaneCollision::~ParticlePlaneCollision()
{}


ParticlePlaneCollision::ParticlePlaneCollision(ParticlePtr particle, PlanePtr plane, float restitution) :
    Collision(restitution)
{
    m_particle = particle;
    m_plane = plane;
}

void ParticlePlaneCollision::do_solveCollision()
{
    //Don't process fixed particles (Let's assume that the ground plane is fixed)
    if (m_particle->isFixed()) return;

    //TODO: Solve ParticlePlane collisions, update particle position and velocity after collision
    //Functions to use:
    //glm::dot(v1, v2): Return the dot product of two vector.
    //Plane::distanceToOrigin(): Return the distance to origin from the plane
    //Plane::normal(): Return the normal of the plane
    //Particle::getRadius(), Particle::getPosition(), Particle::getVelocity(), Particle::setPosition(), Particle::setVelocity()
    
    glm::vec3 particlePos = m_particle->getPosition();
    glm::vec3 planeNormal = m_plane->normal();

    //Compute particle-plane distance
    float distance = glm::dot(particlePos, planeNormal) - m_plane->distanceToOrigin() - m_particle->getRadius();

    //Project the particle on the plane
    glm::vec3 projection = particlePos - distance * planeNormal;

    //Compute post-collision velocity
    glm::vec3 particleVel = m_particle->getVelocity();
    float restitution = m_restitution;
    glm::vec3 postCollisionVel = particleVel - (1.0f + restitution) * glm::dot(particleVel, planeNormal) * planeNormal;

    //Update particle position and velocity
    m_particle->setPosition(projection);
    m_particle->setVelocity(postCollisionVel);

}



bool testParticlePlane(const ParticlePtr &particle, const PlanePtr &plane)
{
    /* Equation of a plane passing through A and normal to n:
   * dot( p - A, n ) = dot( p, n ) - dot( A, n ) = 0
   * dot( A, n ) is stored in the "distanceToOrigin" of the plane.
   *
   * Equation of a particle of radius r centered in c:
   * dot( p - c, p - c ) = r²
   *
   * distance( plane, particle )
   *   = min( distance( plane, c ) - r, 0 )              //definition
   *   = min( abs( dot( c - A, n ) ) - r, 0 )
   *   = min( abs( dot( c, n ) - dot( A, n ) ) - r, 0 )
   *
   * So, there is intersection if distance( plane, particle ) = 0
   * <=> abs( dot( c, n ) - dot( A, n ) ) - r <= 0
   * <=> abs( dot( c, n ) - dot( A, n ) ) <= r
   */

    //TODO: Test collision between particle and plane
    //Functions to use:
    //glm::dot(v1, v2): Return the dot product of two vector.
    //Plane::distanceToOrigin(): Return the distance to origin from the plane
    //Plane::normal(): Return the normal of the plane
    //Particle::getRadius(), Particle::getPosition()

    glm::vec3 particlePos = particle->getPosition();
    glm::vec3 planeNormal = plane->normal();
    float distanceToOrigin = plane->distanceToOrigin();
    float particleRadius = particle->getRadius();
    float distance = glm::dot(particlePos, planeNormal) - distanceToOrigin - particleRadius;
    if (distance <= 0.0f) { 
        return true; 
    }

    return false;
}
